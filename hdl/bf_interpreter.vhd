library ieee;
  use ieee.std_logic_1164.all;
  use ieee.numeric_std.all;

entity bf_interpreter is
  port (
    clk: in std_logic;
    rst: in std_logic;
    LED: out std_logic_vector(7 downto 0) 
  );
end entity;

architecture Behavioral of bf_interpreter is
    type status_t  is (EXEC, LOAD, FINISHED);
    constant NOP:      std_logic_vector(7 downto 0)  := x"00";
    constant OP_IPTR:  std_logic_vector(7 downto 0)  := x"3E";
    constant OP_DPTR:  std_logic_vector(7 downto 0)  := x"3C";
    constant OP_IBYTE: std_logic_vector(7 downto 0)  := x"2B";
    constant OP_DBYTE: std_logic_vector(7 downto 0)  := x"2D";
    constant OP_PRINT: std_logic_vector(7 downto 0)  := x"2E";
    constant OP_INPUT: std_logic_vector(7 downto 0)  := x"2C";
    constant OP_LJUMP: std_logic_vector(7 downto 0)  := x"5D";
    constant OP_RJUMP: std_logic_vector(7 downto 0)  := x"5B";

    signal pc          : unsigned(6 downto 0)  := (others => '0');
    signal target_pc   : unsigned(6 downto 0)  := (others => '0');
    signal ptr         : unsigned(14 downto 0) := (others => '0');
    signal we          : std_logic;
    signal read_addr   : unsigned(14 downto 0);
    signal read_data   : std_logic_vector(7 downto 0);
    signal opcode      : std_logic_vector(7 downto 0);
    signal curr_status : status_t := EXEC;
    signal cell        : std_logic_vector(7 downto 0) := (others => '0');
    signal cell_now    : std_logic_vector(7 downto 0);
    signal moved       : std_logic := '0';
begin
    jump_table_mem_inst: entity work.jump_table_mem

    port map (
      pc     => pc,
      target => target_pc
    );
    
    bf_ram_inst: entity work.bf_ram
    port map (
      clk        => clk,
      we         => we,
      write_addr => ptr,
      read_addr  => read_addr,
      write_data => cell_now,
      read_data  => read_data
    );

    instruction_mem_inst: entity work.instruction_mem
    port map (
      pc          => pc,
      instruction => opcode
    );

    we <= '1' when opcode = OP_IPTR or opcode = OP_DPTR else '0';
    read_addr <= ptr + 1 when opcode = OP_IPTR else
                ptr - 1 when opcode = OP_DPTR else 
                ptr;
    cell_now <= read_data when moved = '1' else cell;
    process(clk)
    begin 
        if rising_edge(clk) then
            if rst = '1' then
                moved       <= '0';
                ptr         <= (others => '0');
                pc          <= (others => '0');
                curr_status <= EXEC;
                cell        <= (others => '0');
                LED         <= (others => '0');
            else
                LED <= (others => '0');
                moved <= '0';
                cell <= cell_now;
                case (curr_status) is
                    when EXEC =>
                        pc <= pc + 1;
                        case (opcode) is
                            when OP_IPTR =>
                                ptr <= ptr + 1;
                                moved <= '1';
                            when OP_DPTR =>
                                ptr <= ptr - 1;
                                moved <= '1';
                            when OP_IBYTE =>
                                cell <= std_logic_vector(unsigned(cell_now) + 1);
                            when OP_DBYTE =>
                                cell <= std_logic_vector(unsigned(cell_now) - 1);
                            when OP_PRINT =>
                                LED <= cell_now;
                            when OP_LJUMP =>
                                if unsigned(cell_now) /= 0 then
                                    pc <= target_pc + 1;
                                end if;
                            when OP_RJUMP =>
                                if unsigned(cell_now) = 0 then
                                    pc <= target_pc + 1;
                                end if;
                            when others =>
                                curr_status <= FINISHED;            
                        end case;
                    when others => null;
                end case;
            end if;
        end if;
    end process;
end architecture;
