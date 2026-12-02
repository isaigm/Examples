#include <random>
#include <iostream>
#include <vector>
#include <fstream>
#include <string>

struct DataSet {
    void loadFromFile(const std::string &path, int skipBytes) { 
        std::ifstream ifs(path);
        std::string line;
        while (getline(ifs, line)) {
            int len = line.size();
            std::vector<bool> row;
            for(int i = skipBytes; i < len; i++)
            {
                bool val = line[i] == '1' ? true : false;
                row.push_back(val);
            }
            int classidx = line[0] - 'A';
            classes.push_back(classidx);
            data.push_back(std::move(row));
        }
    }
    std::vector<int> classes;
    std::vector<std::vector<bool>> data; 
};

struct Group {
    Group(int size) : table(size, false) {}
    void set(uint32_t idx) {
        table[idx] = true;
    }
    void setIndexArray(const std::vector<uint32_t> &&idx) {
        index = idx;
    } 
    std::vector<uint32_t> index;
    std::vector<bool> table;
};

struct Memory {
    Memory(int ngroups, int groupSize, const std::vector<uint32_t> &index) : groups(ngroups, Group(1 << groupSize)) {
        for(int i = 0; i < ngroups; i++) {
            auto &group = groups[i];
            std::vector<uint32_t> curridx;
            for(int j = i * groupSize; j < (i + 1) * groupSize; j++) {
                curridx.push_back(index[j]);
            }
            group.setIndexArray(std::move(curridx));
        }
    }
    void setFromImage(const std::vector<bool> &image) {
        for (auto &group: groups) {
            uint32_t idx = 0;
            for (auto idxImg: group.index) {
                idx = idx << 1;
                idx = idx | uint32_t(image[idxImg]);
            }
            group.set(idx);
        }
    }
    int getScore(const std::vector<bool> &image) {
        int score = 0;
        for (auto &group: groups) {
            uint32_t idx = 0;
            for (auto idxImg: group.index) {
                idx = idx << 1;
                idx = idx | uint32_t(image[idxImg]);
            }
            if (group.table[idx]) score++;
        } 
        return score;     
    }
    std::vector<Group>    groups;
    std::vector<uint32_t> index;
};

struct Model {
    
    Model(int nclasses, int ngroups, int groupSize) : classes(nclasses), groups(ngroups), bitsPerGroup(groupSize) {
        std::vector<uint32_t> index;
        for (int i = 0; i < ngroups * groupSize; i++) index.push_back(i);
        std::random_device rd;
        std::mt19937 eng(rd());
        std::shuffle(index.begin(), index.end(), eng);
        for(int i = 0; i < classes; i++) {
            weights.emplace_back(groups, groupSize, index);
        }
    }
    
    void train(const DataSet &trainSet) {
        int len = trainSet.data.size();
        for (int i = 0; i < len; i++) {
            auto &image  = trainSet.data[i];
            int classidx = trainSet.classes[i];
            weights[classidx].setFromImage(image);
        }
    }

    void dump(const char *fileName) {
        FILE *file = fopen(fileName,  "w");
    const char *header = R"(library ieee;
    use ieee.std_logic_1164.all;
    use ieee.numeric_std.all;

    entity wisard is
        port (
            clk: in std_logic;
            rst: in std_logic
        );
    end entity;

    architecture Behavioral of wisard is 
    
    )";

        fputs(header, file);    
        
        for (int i = 0; i < classes; i++) {
            for (int j = 0; j < weights[i].groups.size(); j++) {
                auto &mem = weights[i].groups[j];
                fprintf(file, "constant class_%d_mem_%d: std_logic_vector(%d downto 0) := \"", i, j, (1 << bitsPerGroup) - 1);
                int memLen = mem.table.size();
                for (int k = 0; k < memLen; k++) {
            
                    fprintf(file, "%d", int(mem.table[memLen - 1 - k]) );
                }
                fprintf(file, "\";\n");
            }
        }
        
        for (int i = 0; i < groups; i++) {
            fprintf(file, "signal addr_%d: std_logic_vector(%d downto 0);\n", i, bitsPerGroup - 1);
        }

        for (int i = 0; i < classes; i++) {
            fprintf(file, "signal class_%d_score: std_logic_vector(%d downto 0);\n", i, groups - 1);
        }
        
        fprintf(file, "signal curr_image: std_logic_vector(%d downto 0);\n", bitsPerGroup * groups - 1);
        fprintf(file, "begin\n");
        
        for (int i = 0; i < groups; i++) {
            fprintf(file, "addr_%d <= ", i);
            auto &indexArray = weights[0].groups[i].index;
            for (int j = 0; j < indexArray.size(); j++)
            {
                if (j == indexArray.size() - 1) {
                    fprintf(file, "curr_image(%d);\n", indexArray[j]);
                }else 
                {
                    fprintf(file, "curr_image(%d) & ", indexArray[j]);
                }
            }
        }
        
        for (int i = 0; i < classes; i++) {
            fprintf(file, "class_%d_score <= ", i);
            for (int j = 0; j < groups; j++) {
                if (j == groups - 1) {
                    fprintf(file, "class_%d_mem_%d(to_integer(unsigned(addr_%d)));\n", i, j, j);
                }else 
                {
                    fprintf(file, "class_%d_mem_%d(to_integer(unsigned(addr_%d))) & ", i, j, j);

                }                
            }
        }

        fprintf(file, "end architecture;\n");

        fclose(file);
    }

    void classify(const DataSet &trainSet)
    {
        int hits = 0;
        int len = trainSet.data.size();
        for (int i = 0; i < len; i++) {
            auto &image  = trainSet.data[i];
            int classidx = trainSet.classes[i];
            std::vector<int> scores(classes, 0);
            for (int j = 0; j < classes; j++) {
                scores[j] = weights[j].getScore(image);
            }
            int maxScore       = scores[0];
            int predictedClass = 0;
            for (int j = 0; j < classes; j++) {
                if (maxScore < scores[j]) {
                    maxScore = scores[j];
                    predictedClass = j;
                }
            }
            if (predictedClass == classidx) {
                hits++;
            }
        }
        std::cout << hits << "/" << len << "\n"; 
    }
    std::vector<Memory> weights;
    int classes;
    int groups;
    int bitsPerGroup;
};

int main() {
    
    std::string trainPath = "train.txt";
    std::string testPath  = "test.txt";
    
    Model model(3, 32, 8);
    DataSet trainSet, testSet;
    
    trainSet.loadFromFile(trainPath, 2);
    testSet.loadFromFile(testPath, 2);

    model.train(trainSet);
    model.classify(testSet);

    model.dump("wisard.vhd");

    return 0;
}
