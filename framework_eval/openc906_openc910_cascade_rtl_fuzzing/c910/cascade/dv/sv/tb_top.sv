import "DPI-C" function string getenv(input string env_name);

module tb_top #(
    // The two below must be equal.
    // TODO: Adjust this so it makes sense with c910
    parameter int unsigned InstrMemDepth = 1 << 14, // 0x0 - 0x3fff
    parameter int unsigned DataMemDepth  = 1 << 14, // 0x4000 - 0x7fff
    // parameter int unsigned InstrMemDepth = 1 << 18, // 0x0 - 0x3ffff (byte by byte)
    // parameter int unsigned DataMemDepth  = 1 << 18, // 0x40000 - 0x7ffff (byte by byte)

    // Derived parameters
    localparam int unsigned InstrMemAw = $clog2(InstrMemDepth),
    localparam int unsigned DataMemAw = $clog2(DataMemDepth),

    localparam type data_t = logic [127:0],
    localparam type strb_t = logic [15:0], // The strobe is bytewise
    localparam type addr_t = logic [39:0] // forcing to comply with RTL design
)();

    timeunit 1ns;
    timeprecision 100ps;

    localparam time CLK_PERIOD          = 50ns;
    localparam time APPL_DELAY          = 10ns;
    localparam time ACQ_DELAY           = 30ns;
    localparam unsigned RST_CLK_CYCLES  = 10;
    localparam unsigned TOT_STIMS       = 10000;
    localparam unsigned TIMEOUT_LIM     = 1000;

    localparam addr_t ADDR_STOP_SIG = 0;
    localparam addr_t ADDR_TRAP_SIG = 8;

    logic clk;
    logic rst_n;

    clk_rst_gen #(
        .CLK_PERIOD     (CLK_PERIOD),
        .RST_CLK_CYCLES (RST_CLK_CYCLES)
    ) i_clk_rst_gen (
        .clk_o  (clk),
        .rst_no (rst_n)
    );

    // logic  instr_mem_req;
    // addr_t instr_mem_addr;
    // data_t instr_mem_wdata;
    // strb_t instr_mem_strb;
    // logic  instr_mem_we;
    // data_t instr_mem_rdata;

    logic  data_mem_req;
    addr_t data_mem_addr;
    data_t data_mem_wdata;
    strb_t data_mem_strb;
    logic  data_mem_we;
    data_t data_mem_rdata;

    c910_big_soc i_dut (
        .clk_i(clk),
        .rst_ni(rst_n),

        // .instr_mem_req(instr_mem_req),
        // .instr_mem_addr(instr_mem_addr),
        // .instr_mem_wdata(instr_mem_wdata),
        // .instr_mem_strb(instr_mem_strb),
        // .instr_mem_we(instr_mem_we),
        // .instr_mem_rdata(instr_mem_rdata),

        .data_mem_req(data_mem_req),
        .data_mem_addr(data_mem_addr),
        .data_mem_wdata(data_mem_wdata),
        .data_mem_strb(data_mem_strb),
        .data_mem_we(data_mem_we),
        .data_mem_rdata(data_mem_rdata)
    );

    initial begin: application_block
        wait (rst_n);

        @(posedge clk);
        #(APPL_DELAY);
    end

    initial begin: acquisition_block
        bit got_stop_req, got_pc_dontcare;
        int remaining_before_stop;
        int step_id;
        int simlen;

        int int_req_dump_id = 1;

        wait (rst_n);

        got_pc_dontcare = 0;
        got_stop_req = 0;
        step_id = 0;
        remaining_before_stop = 50;
        simlen = getenv("SIMLEN").atoi();

        forever begin
            @(posedge clk);
            #(APPL_DELAY);

            // Check whether got a stop request
            if (!got_stop_req &&
                    data_mem_req &&
                    data_mem_we &&
                    // data_mem_wdata == 0 &&
                    data_mem_addr == 0) begin
                $display("Found a stop request. Stopping the benchmark after", remaining_before_stop, " more ticks.");
                got_stop_req = 1;
            end

            // Register dumps
            if (!got_stop_req &&
                    data_mem_req &&
                    data_mem_we &&
                    // data_mem_wdata == 0 &&
                    data_mem_addr == 32'h10) begin
                if ($isunknown(data_mem_wdata))
                    $display("Dump of reg x%02d: 0x%08h", int_req_dump_id, 64'hbadcab1ebadcab1e);
                else
                    $display("Dump of reg x%02d: 0x%08h", int_req_dump_id, data_mem_wdata & 64'hFFFFFFFF);
                int_req_dump_id += 1;
            end

            // Check whether got an exception signal
            if (!got_stop_req &&
                    data_mem_req &&
                    data_mem_we &&
                    // data_mem_wdata == 0 &&
                    data_mem_addr == ADDR_TRAP_SIG) begin
                if (getenv("DONTSTOP_TB_ON_TRAP") == null || getenv("DONTSTOP_TB_ON_TRAP").atoi() != 1) begin
                    $display("Found an exception signal. Stopping the benchmark after %d more ticks, since DONTSTOP_TB_ON_TRAP is not 1.", remaining_before_stop);
                    got_stop_req = 1;
                end
                else
                    $display("Found an exception signal. Not stopping.");
            end

            // TODO: Find where smth like "next_pc" is in C910
            // // Check whether the PC is X (dont't care).
            // if (step_id >= 10 &&
            //         !got_pc_dontcare &&
            //         $isunknown(i_dut.x_soc.<TODO>.next_pc)) begin
            //     $display("PC has become X! Stopping the benchmark after ", remaining_before_stop, " more ticks.");
            //     got_stop_req = 1;
            //     got_pc_dontcare = 1;
            // end

            // Decrement if got a stop request.
            if (got_stop_req)
                if (remaining_before_stop-- == 0)
                    break;

            // "Natural" stop since SIMLEN has been reached
            if (step_id == simlen-1) begin
                $display("Reached SIMLEN (%d cycles). Stopping.", simlen);
                break;
            end

            step_id++;
        end

        $stop();
    end


endmodule