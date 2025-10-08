`define NOISA

`timescale 1ns/100ps

`define CLK_PERIOD          10
`define TCLK_PERIOD         40
`define MAX_RUN_TIME        700000000

`define SOC_TOP             top.x_big_soc.x_soc
`define RTL_MEM             top.x_big_soc.x_soc.x_axi_slave128.x_f_spsram_524288x128_L
//`define RTL_MEM2            top.x_soc.x_axi_slave128.x_f_spsram_524288x128_H

`define APB_BASE_ADDR       40'h3_0000_0000

`define CPU_TOP             top.x_big_soc.x_soc.x_cpu_sub_system_axi.x_c906_wrapper.x_cpu_top
`define tb_retire0          `CPU_TOP.core0_pad_retire
`define retire0_pc          `CPU_TOP.core0_pad_retire_pc[39:0]
`define CPU_CLK             `CPU_TOP.pll_core_cpuclk
`define CPU_RST             `CPU_TOP.pad_cpu_rst_b


module top(
  input wire clk
);
  reg jclk;
  reg rst_b;
  reg jrst_b;
  reg jtap_en;
  wire jtg_tms;
  wire jtg_tdi;
  wire jtg_tdo;
  wire  pad_yy_gate_clk_en_b;
  
  static integer FILE;
  
  wire uart0_sin;
  wire [7:0]b_pad_gpio_porta;
  
  assign pad_yy_gate_clk_en_b = 1'b1;
  
  //initial
  //begin
  //  clk =0;
  //  forever begin
  //    #(`CLK_PERIOD/2) clk = ~clk;
  //  end
  //end
  


  integer jclkCnt;
  initial 
  begin 
    jclk = 0;
    jclkCnt = 0;
    //forever begin
    //  #(`TCLK_PERIOD/2) jclk = ~jclk;
    //end
  end
  always@(posedge clk) begin
    if(jclkCnt < `TCLK_PERIOD / `CLK_PERIOD / 2 - 1) begin
      jclkCnt = jclkCnt + 1;
    end
    else begin
      jclkCnt = 0;
      jclk = !jclk;
    end
  end
  
  integer rst_bCnt;
  initial
  begin
    rst_bCnt = 0;
    rst_b = 1;
    //#100;
    //rst_b = 0;
    //#100;
    //rst_b = 1;
  end

  always@(posedge clk) begin
    rst_bCnt = rst_bCnt + 1;
    if(rst_bCnt > 10 && rst_bCnt < 20) rst_b = 0;
    else if(rst_bCnt > 20) rst_b = 1;
  end
  
  integer jrstCnt;
  initial
  begin
    jrst_b = 1;
    jrstCnt = 0;
    //#400;
    //jrst_b = 0;
    //#400;
    //jrst_b = 1;
  end
  always@(posedge clk) begin
    jrstCnt = jrstCnt + 1;
    if(jrstCnt > 40 && jrstCnt < 80) jrst_b = 0;
    else if(jrstCnt > 80) jrst_b = 1;
  end
  
  // Internal signals
  wire             data_mem_req_w;
  wire             data_mem_we_w;
  wire [18:0]    data_mem_addr_w;
  wire [127:0] data_mem_wdata_w;
  wire [15:0] data_mem_strb_w;
  wire [127:0] data_mem_rdata_w;

  big_soc x_big_soc(
    .clk_big                  ( clk                  ),
    //.b_pad_gpio_porta         ( b_pad_gpio_porta     ),
    .i_pad_jtg_trst_b_ssoc    ( jrst_b               ),
    .i_pad_jtg_tclk_ssoc      ( jclk                 ),
    .i_pad_jtg_tdi_ssoc       ( jtg_tdi              ),
    .i_pad_jtg_tms_ssoc       ( jtg_tms              ),
    .i_pad_uart0_sin_ssoc     ( uart0_sin            ),
    .o_pad_jtg_tdo_ssoc       ( jtg_tdo              ),
    .o_pad_uart0_sout_ssoc    ( uart0_sout           ),
    .rst_big                  ( rst_b                ),
    .data_mem_req        (data_mem_req_w           ),
    .data_mem_we         (data_mem_we_w            ),
    .data_mem_addr      (data_mem_addr_w          ),
    .data_mem_wdata    (data_mem_wdata_w         ),
    .data_mem_strb      (data_mem_strb_w          ),
    .data_mem_rdata     (data_mem_rdata_w         )
  );
  // integer i;
  // bit [31:0] mem_init_temp [65536];
  // bit [31:0] mem_inst_temp [65536];
  // bit [31:0] mem_data_temp [65536];
  // integer j;
  // initial
  // begin
  //   $display("\t********* Init Program *********");
  //   $display("\t********* Wipe memory to 0 *********");
  //   for(i=0; i < 32'h16384; i=i+1)
  //   begin
  //      `RTL_MEM.ram0.mem[i][7:0] = 8'h0;
  //      `RTL_MEM.ram1.mem[i][7:0] = 8'h0;
  //      `RTL_MEM.ram2.mem[i][7:0] = 8'h0;
  //      `RTL_MEM.ram3.mem[i][7:0] = 8'h0;
  //      `RTL_MEM.ram4.mem[i][7:0] = 8'h0;
  //      `RTL_MEM.ram5.mem[i][7:0] = 8'h0;
  //      `RTL_MEM.ram6.mem[i][7:0] = 8'h0;
  //      `RTL_MEM.ram7.mem[i][7:0] = 8'h0;
  //      `RTL_MEM.ram8.mem[i][7:0] = 8'h0;
  //      `RTL_MEM.ram9.mem[i][7:0] = 8'h0;
  //     `RTL_MEM.ram10.mem[i][7:0] = 8'h0;
  //     `RTL_MEM.ram11.mem[i][7:0] = 8'h0;
  //     `RTL_MEM.ram12.mem[i][7:0] = 8'h0;
  //     `RTL_MEM.ram13.mem[i][7:0] = 8'h0;
  //     `RTL_MEM.ram14.mem[i][7:0] = 8'h0;
  //     `RTL_MEM.ram15.mem[i][7:0] = 8'h0;
  //   end
  
  //   $display("\t********* Read program *********");
  //   //$readmemh("init.pat", mem_init_temp);
  //   $readmemh("inst.pat", mem_inst_temp);
  //   $readmemh("data.pat", mem_data_temp);


  //   // Uncomment to introduce jump:
  //   // // pwn asm -c riscv64 "li a0, 1" "slli a0, a0, 31" "jalr x0, a0"
  //   // // 05457e0567000500
  //   // `RTL_MEM.ram0.mem[0][7:0] = 8'h05;
  //   // `RTL_MEM.ram1.mem[0][7:0] = 8'h45;
  //   // //                slli a0, a0, 31 = len(bin(INST_OFFSET << 4))-3
  //   // //                            vvv
  //   // `RTL_MEM.ram2.mem[0][7:0] = 8'h72;
  //   // `RTL_MEM.ram3.mem[0][7:0] = 8'h05;
  //   // `RTL_MEM.ram4.mem[0][7:0] = 8'h67;
  //   // `RTL_MEM.ram5.mem[0][7:0] = 8'h00;
  //   // `RTL_MEM.ram6.mem[0][7:0] = 8'h05;
  //   // `RTL_MEM.ram7.mem[0][7:0] = 8'h00;

  //   // offset >> 4
  //   `define INST_OFFSET 32'h0000000
  //   `define DATA_OFFSET 32'h0004000

  //   i=32'h0;
  //   for(; i < 32'h16384; i=i+1)
  //   begin
  //      assert(i+`INST_OFFSET != 0)
  //      `RTL_MEM.ram0.mem[i+`INST_OFFSET][7:0] = 8'h0;
  //      `RTL_MEM.ram1.mem[i+`INST_OFFSET][7:0] = 8'h0;
  //      `RTL_MEM.ram2.mem[i+`INST_OFFSET][7:0] = 8'h0;
  //      `RTL_MEM.ram3.mem[i+`INST_OFFSET][7:0] = 8'h0;
  //      `RTL_MEM.ram4.mem[i+`INST_OFFSET][7:0] = 8'h0;
  //      `RTL_MEM.ram5.mem[i+`INST_OFFSET][7:0] = 8'h0;
  //      `RTL_MEM.ram6.mem[i+`INST_OFFSET][7:0] = 8'h0;
  //      `RTL_MEM.ram7.mem[i+`INST_OFFSET][7:0] = 8'h0;
  //      `RTL_MEM.ram8.mem[i+`INST_OFFSET][7:0] = 8'h0;
  //      `RTL_MEM.ram9.mem[i+`INST_OFFSET][7:0] = 8'h0;
  //     `RTL_MEM.ram10.mem[i+`INST_OFFSET][7:0] = 8'h0;
  //     `RTL_MEM.ram11.mem[i+`INST_OFFSET][7:0] = 8'h0;
  //     `RTL_MEM.ram12.mem[i+`INST_OFFSET][7:0] = 8'h0;
  //     `RTL_MEM.ram13.mem[i+`INST_OFFSET][7:0] = 8'h0;
  //     `RTL_MEM.ram14.mem[i+`INST_OFFSET][7:0] = 8'h0;
  //     `RTL_MEM.ram15.mem[i+`INST_OFFSET][7:0] = 8'h0;
  //   end
  //   i=32'h0;
  //   for(; i < 32'h16384; i=i+1)
  //   begin
  //      `RTL_MEM.ram0.mem[i+`DATA_OFFSET][7:0] = 8'h0;
  //      `RTL_MEM.ram1.mem[i+`DATA_OFFSET][7:0] = 8'h0;
  //      `RTL_MEM.ram2.mem[i+`DATA_OFFSET][7:0] = 8'h0;
  //      `RTL_MEM.ram3.mem[i+`DATA_OFFSET][7:0] = 8'h0;
  //      `RTL_MEM.ram4.mem[i+`DATA_OFFSET][7:0] = 8'h0;
  //      `RTL_MEM.ram5.mem[i+`DATA_OFFSET][7:0] = 8'h0;
  //      `RTL_MEM.ram6.mem[i+`DATA_OFFSET][7:0] = 8'h0;
  //      `RTL_MEM.ram7.mem[i+`DATA_OFFSET][7:0] = 8'h0;
  //      `RTL_MEM.ram8.mem[i+`DATA_OFFSET][7:0] = 8'h0;
  //      `RTL_MEM.ram9.mem[i+`DATA_OFFSET][7:0] = 8'h0;
  //     `RTL_MEM.ram10.mem[i+`DATA_OFFSET][7:0] = 8'h0;
  //     `RTL_MEM.ram11.mem[i+`DATA_OFFSET][7:0] = 8'h0;
  //     `RTL_MEM.ram12.mem[i+`DATA_OFFSET][7:0] = 8'h0;
  //     `RTL_MEM.ram13.mem[i+`DATA_OFFSET][7:0] = 8'h0;
  //     `RTL_MEM.ram14.mem[i+`DATA_OFFSET][7:0] = 8'h0;
  //     `RTL_MEM.ram15.mem[i+`DATA_OFFSET][7:0] = 8'h0;
  //   end

  //   $display("\t********* Load program to memory *********");
  //   // i=0;
  //   // for(j=0;i<32'h4000;i=j/4)
  //   // begin
  //   //    `RTL_MEM.ram0.mem[i][7:0] = mem_init_temp[j][31:24];
  //   //    `RTL_MEM.ram1.mem[i][7:0] = mem_init_temp[j][23:16];
  //   //    `RTL_MEM.ram2.mem[i][7:0] = mem_init_temp[j][15: 8];
  //   //    `RTL_MEM.ram3.mem[i][7:0] = mem_init_temp[j][ 7: 0];
  //   //   j = j+1;
  //   //    `RTL_MEM.ram4.mem[i][7:0] = mem_init_temp[j][31:24];
  //   //    `RTL_MEM.ram5.mem[i][7:0] = mem_init_temp[j][23:16];
  //   //    `RTL_MEM.ram6.mem[i][7:0] = mem_init_temp[j][15: 8];
  //   //    `RTL_MEM.ram7.mem[i][7:0] = mem_init_temp[j][ 7: 0];
  //   //   j = j+1;
  //   //    `RTL_MEM.ram8.mem[i][7:0] = mem_init_temp[j][31:24];
  //   //    `RTL_MEM.ram9.mem[i][7:0] = mem_init_temp[j][23:16];
  //   //   `RTL_MEM.ram10.mem[i][7:0] = mem_init_temp[j][15: 8];
  //   //   `RTL_MEM.ram11.mem[i][7:0] = mem_init_temp[j][ 7: 0];
  //   //   j = j+1;
  //   //   `RTL_MEM.ram12.mem[i][7:0] = mem_init_temp[j][31:24];
  //   //   `RTL_MEM.ram13.mem[i][7:0] = mem_init_temp[j][23:16];
  //   //   `RTL_MEM.ram14.mem[i][7:0] = mem_init_temp[j][15: 8];
  //   //   `RTL_MEM.ram15.mem[i][7:0] = mem_init_temp[j][ 7: 0];
  //   //   j = j+1;
  //   // end
  //   i=32'h0;
  //   for(j=0;i<32'h4000;i=j/4)
  //   begin
  //      `RTL_MEM.ram0.mem[i+`INST_OFFSET][7:0] = mem_inst_temp[j][31:24];
  //      `RTL_MEM.ram1.mem[i+`INST_OFFSET][7:0] = mem_inst_temp[j][23:16];
  //      `RTL_MEM.ram2.mem[i+`INST_OFFSET][7:0] = mem_inst_temp[j][15: 8];
  //      `RTL_MEM.ram3.mem[i+`INST_OFFSET][7:0] = mem_inst_temp[j][ 7: 0];
  //     j = j+1;
  //      `RTL_MEM.ram4.mem[i+`INST_OFFSET][7:0] = mem_inst_temp[j][31:24];
  //      `RTL_MEM.ram5.mem[i+`INST_OFFSET][7:0] = mem_inst_temp[j][23:16];
  //      `RTL_MEM.ram6.mem[i+`INST_OFFSET][7:0] = mem_inst_temp[j][15: 8];
  //      `RTL_MEM.ram7.mem[i+`INST_OFFSET][7:0] = mem_inst_temp[j][ 7: 0];
  //     j = j+1;
  //      `RTL_MEM.ram8.mem[i+`INST_OFFSET][7:0] = mem_inst_temp[j][31:24];
  //      `RTL_MEM.ram9.mem[i+`INST_OFFSET][7:0] = mem_inst_temp[j][23:16];
  //     `RTL_MEM.ram10.mem[i+`INST_OFFSET][7:0] = mem_inst_temp[j][15: 8];
  //     `RTL_MEM.ram11.mem[i+`INST_OFFSET][7:0] = mem_inst_temp[j][ 7: 0];
  //     j = j+1;
  //     `RTL_MEM.ram12.mem[i+`INST_OFFSET][7:0] = mem_inst_temp[j][31:24];
  //     `RTL_MEM.ram13.mem[i+`INST_OFFSET][7:0] = mem_inst_temp[j][23:16];
  //     `RTL_MEM.ram14.mem[i+`INST_OFFSET][7:0] = mem_inst_temp[j][15: 8];
  //     `RTL_MEM.ram15.mem[i+`INST_OFFSET][7:0] = mem_inst_temp[j][ 7: 0];
  //     j = j+1;
  //   end
  //   i=32'h0;
  //   for(j=0;i<32'h4000;i=j/4)
  //   begin
  //      `RTL_MEM.ram0.mem[i+`DATA_OFFSET][7:0] = mem_data_temp[j][31:24];
  //      `RTL_MEM.ram1.mem[i+`DATA_OFFSET][7:0] = mem_data_temp[j][23:16];
  //      `RTL_MEM.ram2.mem[i+`DATA_OFFSET][7:0] = mem_data_temp[j][15: 8];
  //      `RTL_MEM.ram3.mem[i+`DATA_OFFSET][7:0] = mem_data_temp[j][ 7: 0];
  //     j = j+1;
  //      `RTL_MEM.ram4.mem[i+`DATA_OFFSET][7:0] = mem_data_temp[j][31:24];
  //      `RTL_MEM.ram5.mem[i+`DATA_OFFSET][7:0] = mem_data_temp[j][23:16];
  //      `RTL_MEM.ram6.mem[i+`DATA_OFFSET][7:0] = mem_data_temp[j][15: 8];
  //      `RTL_MEM.ram7.mem[i+`DATA_OFFSET][7:0] = mem_data_temp[j][ 7: 0];
  //     j = j+1;
  //      `RTL_MEM.ram8.mem[i+`DATA_OFFSET][7:0] = mem_data_temp[j][31:24];
  //      `RTL_MEM.ram9.mem[i+`DATA_OFFSET][7:0] = mem_data_temp[j][23:16];
  //     `RTL_MEM.ram10.mem[i+`DATA_OFFSET][7:0] = mem_data_temp[j][15: 8];
  //     `RTL_MEM.ram11.mem[i+`DATA_OFFSET][7:0] = mem_data_temp[j][ 7: 0];
  //     j = j+1;
  //     `RTL_MEM.ram12.mem[i+`DATA_OFFSET][7:0] = mem_data_temp[j][31:24];
  //     `RTL_MEM.ram13.mem[i+`DATA_OFFSET][7:0] = mem_data_temp[j][23:16];
  //     `RTL_MEM.ram14.mem[i+`DATA_OFFSET][7:0] = mem_data_temp[j][15: 8];
  //     `RTL_MEM.ram15.mem[i+`DATA_OFFSET][7:0] = mem_data_temp[j][ 7: 0];
  //     j = j+1;
  //   end

  // for(i=32'h0;i<32'h8;i++)
  //   begin
  //     $display("Mem dump at %x: %x%x%x%x%x%x%x%x%x%x%x%x%x%x%x%x", i+`INST_OFFSET,
  //          `RTL_MEM.ram0.mem[i+`INST_OFFSET][7:0],
  //          `RTL_MEM.ram1.mem[i+`INST_OFFSET][7:0],
  //          `RTL_MEM.ram2.mem[i+`INST_OFFSET][7:0],
  //          `RTL_MEM.ram3.mem[i+`INST_OFFSET][7:0],
  //          `RTL_MEM.ram4.mem[i+`INST_OFFSET][7:0],
  //          `RTL_MEM.ram5.mem[i+`INST_OFFSET][7:0],
  //          `RTL_MEM.ram6.mem[i+`INST_OFFSET][7:0],
  //          `RTL_MEM.ram7.mem[i+`INST_OFFSET][7:0],
  //          `RTL_MEM.ram8.mem[i+`INST_OFFSET][7:0],
  //          `RTL_MEM.ram9.mem[i+`INST_OFFSET][7:0],
  //         `RTL_MEM.ram10.mem[i+`INST_OFFSET][7:0],
  //         `RTL_MEM.ram11.mem[i+`INST_OFFSET][7:0],
  //         `RTL_MEM.ram12.mem[i+`INST_OFFSET][7:0],
  //         `RTL_MEM.ram13.mem[i+`INST_OFFSET][7:0],
  //         `RTL_MEM.ram14.mem[i+`INST_OFFSET][7:0],
  //         `RTL_MEM.ram15.mem[i+`INST_OFFSET][7:0]);
  //   end

  //   for(i=32'h0;i<32'h8;i++)
  //   begin
  //     $display("Mem dump at %x: %x%x%x%x%x%x%x%x%x%x%x%x%x%x%x%x", i,
  //          `RTL_MEM.ram0.mem[i][7:0],
  //          `RTL_MEM.ram1.mem[i][7:0],
  //          `RTL_MEM.ram2.mem[i][7:0],
  //          `RTL_MEM.ram3.mem[i][7:0],
  //          `RTL_MEM.ram4.mem[i][7:0],
  //          `RTL_MEM.ram5.mem[i][7:0],
  //          `RTL_MEM.ram6.mem[i][7:0],
  //          `RTL_MEM.ram7.mem[i][7:0],
  //          `RTL_MEM.ram8.mem[i][7:0],
  //          `RTL_MEM.ram9.mem[i][7:0],
  //         `RTL_MEM.ram10.mem[i][7:0],
  //         `RTL_MEM.ram11.mem[i][7:0],
  //         `RTL_MEM.ram12.mem[i][7:0],
  //         `RTL_MEM.ram13.mem[i][7:0],
  //         `RTL_MEM.ram14.mem[i][7:0],
  //         `RTL_MEM.ram15.mem[i][7:0]);
  //   end
  // end


  integer clkCnt;
  always@(posedge clk) begin
    clkCnt = clkCnt + 1;
    if(clkCnt > `MAX_RUN_TIME) begin
      $display("**********************************************");
      $display("*   meeting max simulation time, stop!       *");
      $display("**********************************************");
      FILE = $fopen("run_case.report","w");
      $fwrite(FILE,"TEST FAIL");   
      $finish;
    end
  end
  initial
  begin
    clkCnt = 0;
  //#(`MAX_RUN_TIME * `CLK_PERIOD);
  //  $display("**********************************************");
  //  $display("*   meeting max simulation time, stop!       *");
  //  $display("**********************************************");
  //  FILE = $fopen("run_case.report","w");
  //  $fwrite(FILE,"TEST FAIL");   
  //$finish;
  end
  
  reg [31:0] retire_inst_in_period;
  reg [31:0] cycle_count;
  
  `define LAST_CYCLE 50000
  always @(posedge clk or negedge rst_b)
  begin
    if(!rst_b)
      cycle_count[31:0] <= 32'b1;
    else 
      cycle_count[31:0] <= cycle_count[31:0] + 1'b1;
  end
  
  
  always @(posedge clk or negedge rst_b)
  begin
    if(!rst_b) //reset to zero
      retire_inst_in_period[31:0] <= 32'b0;
    else if( (cycle_count[31:0] % `LAST_CYCLE) == 0)//check and reset retire_inst_in_period every 50000 cycles
    begin
      if(retire_inst_in_period[31:0] == 0)begin
        $display("*************************************************************");
        $display("* Error: There is no instructions retired in the last %d cycles! *", `LAST_CYCLE);
        $display("*              Simulation Fail and Finished!                *");
        $display("*************************************************************");
        $write("pc: %08x \n", `retire0_pc);
        //#10;
        FILE = $fopen("run_case.report","w");
        $fwrite(FILE,"TEST FAIL");   
  
        $finish;
      end
      retire_inst_in_period[31:0] <= 32'b0;
    end
  else if(`tb_retire0)
  begin
    $write("pc: %08x \n", `retire0_pc);
    retire_inst_in_period[31:0] <= retire_inst_in_period[31:0] + 1'b1;
  end
  end
  
  
  
reg [39:0] cpu_awaddr;
reg [3:0]  cpu_awlen;
reg [15:0] cpu_wstrb;
reg        cpu_wvalid;
reg [63:0] value0;
reg [63:0] value1;
  
  
always @(posedge clk)
begin
  cpu_awlen[3:0]   <= `SOC_TOP.biu_pad_awlen[3:0];
  cpu_awaddr[39:0] <= `SOC_TOP.biu_pad_awaddr[39:0];
  cpu_wvalid       <= `SOC_TOP.biu_pad_wvalid;
  cpu_wstrb        <= `SOC_TOP.biu_pad_wstrb;
  value0           <= `CPU_TOP.x_aq_top_0.x_aq_core.x_aq_rtu_top.x_aq_rtu_wb.wb_wb0_data[63:0];
  value1           <= `CPU_TOP.x_aq_top_0.x_aq_core.x_aq_rtu_top.x_aq_rtu_wb.wb_wb1_data[63:0];
end
  
always @(posedge clk)
begin
  if((value0 == 64'h444333222) || (value1 == 64'h444333222))
  begin
   $display("\n**********************************************");
   $display("*    simulation finished successfully        *");
   $display("**********************************************");
  //#10;
   FILE = $fopen("run_case.report","a");
   $fwrite(FILE,"TEST PASS");   
   $fclose(FILE);

   $finish;
  end
  else if ((value0 == 64'h2382348720) || (value1 == 64'h2382348720))
  begin
   $display("**********************************************");
   $display("*    simulation finished with error          *");
   $display("**********************************************");
   //#10;
   FILE = $fopen("run_case.report","a");
   $fwrite(FILE,"TEST FAIL");   
   $fclose(FILE);

   $finish;
  end

  else if((cpu_awlen[3:0] == 4'b0) &&
     (cpu_awaddr[31:0] == 32'h10015000) &&
      cpu_wvalid)
  begin
   FILE = $fopen("run_case.report","a");
    if(cpu_wstrb[15:0] == 16'hf) begin
      $write("%c", `SOC_TOP.biu_pad_wdata[7:0]);
      $fwrite(FILE,"%c",`SOC_TOP.biu_pad_wdata[7:0]);
      $fclose(FILE);
   end
   else if(cpu_wstrb[15:0] == 16'hf0) begin
      $write("%c", `SOC_TOP.biu_pad_wdata[39:32]);
      $fwrite(FILE,"%c",`SOC_TOP.biu_pad_wdata[39:32]);
      $fclose(FILE);
   end
   else if(cpu_wstrb[15:0] == 16'hf00) begin
      $write("%c", `SOC_TOP.biu_pad_wdata[71:64]);
      $fwrite(FILE,"%c",`SOC_TOP.biu_pad_wdata[71:64]);
      $fclose(FILE);
   end
   else if(cpu_wstrb[15:0] == 16'hf000) begin
      $write("%c", `SOC_TOP.biu_pad_wdata[103:96]);
      $fwrite(FILE,"%c",`SOC_TOP.biu_pad_wdata[103:96]);
      $fclose(FILE);
   end
  end

end
  
  
`ifndef NO_DUMP  
initial
begin
`ifdef NC_SIM
  $dumpfile("test.vcd");
  $dumpvars;  
`else
   `ifdef IVERILOG_SIM
     $dumpfile("test.vcd");
     $dumpvars;  
   `else
     $display("######time:%d, Dump start######",$time);
     $fsdbDumpvars();
   `endif
`endif
end
`endif
  
//   assign jtg_tdi = 1'b0;
//   assign jtg_tms = 1'b0;
//   assign uart0_sin = 1'b1;
  
// soc x_soc(
//   .i_pad_clk           ( clk                  ),
//   .b_pad_gpio_porta    ( b_pad_gpio_porta     ),
//   .i_pad_jtg_trst_b    ( jrst_b               ),
//   .i_pad_jtg_nrst_b    ( rst_b                ),
//   .i_pad_jtg_tclk      ( jclk                 ),
//   .i_pad_jtg_tdi       ( jtg_tdi              ),
//   .i_pad_jtg_tms       ( jtg_tms              ),
//   .i_pad_uart0_sin     ( uart0_sin            ),
//   .o_pad_jtg_tdo       ( jtg_tdo              ),
//   .o_pad_uart0_sout    ( uart0_sout           ),
//   .i_pad_rst_b         ( rst_b                )
// );
  
endmodule
