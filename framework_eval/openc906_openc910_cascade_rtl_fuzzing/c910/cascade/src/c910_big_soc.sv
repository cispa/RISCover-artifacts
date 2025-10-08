/* This module instantiates the base c910 SoC and implements an adaptation of Cascade's SRAM 
 * The module enables using the SRAM's memory management on the base SoC's DRAM.
*/

`define SOC_TOP             c910_big_soc.x_soc
`define RTL_MEM             c910_big_soc.x_soc.x_axi_slave128.x_f_spsram_large
`define CPU_TOP             c910_big_soc.x_soc.x_cpu_sub_system_axi.x_rv_integration_platform.x_cpu_top
`define HW_TOP              c910_big_soc.x_soc.x_cpu_sub_system_axi.x_rv_integration_platform.x_cpu_top.x_ct_top_0.x_ct_hpcp_top

//`define APB_BASE_ADDR       40'hb0000000

module c910_big_soc#(
  parameter int Width           = 128,         // 128 bits (8 bits per ram bank)
  parameter int Depth           = 1 << 21,     // 132 MB total / 16B per word = 2^21 words
  //parameter int Depth           = 1 << 15, // 64KB for instructions; 64KB for data
  //parameter int Depth           = 1 << 19,  // 0x0000 - 0x3fff instructions ; 0x4000 - 0x7fff data
                                           // 0x00000 - 0x3ffff & 0x40000 - 0x7ffff if going byte-by-byte

  parameter bit PreloadELF = 1,
  parameter logic [63:0] RelocateRequestUp = '0,

  localparam int WidthBytes = Width >> 3,
  localparam int Aw         = $clog2(Depth),
//  localparam bit [Aw-1:0] AddrMask = {Aw{1'b1}}
  localparam bit [39:0] AddrMask = {40{1'b1}}
)(
    input wire clk_i,
    input wire rst_ni,

    //Signals for Cascade
    output  logic             data_mem_req,
    output  logic             data_mem_we,
    output  logic [Aw-1:0]    data_mem_addr,
    output  logic [Width-1:0] data_mem_wdata,
    output  logic [(Width/8)-1:0] data_mem_strb, //byte-wise strobe
    output  logic [Width-1:0] data_mem_rdata,
    output  logic [31:0]      waddr,
    output  logic [63:0]      instructions_count
);

  // Internal signals
  wire             data_mem_req_int;
  wire             data_mem_we_int;
  wire [Aw-1:0]    data_mem_addr_int;
  wire [Width-1:0] data_mem_wdata_int;
  wire [(Width/8)-1:0] data_mem_strb_int;
  wire [31:0]      waddr_int;
  wire [63:0]      instr_counter_int;

  // Assign internal signals to output signals
  assign data_mem_req   = data_mem_req_int;
  assign data_mem_we    = data_mem_we_int;
  assign data_mem_addr  = data_mem_addr_int;
  assign data_mem_wdata = data_mem_wdata_int;
  assign data_mem_strb  = data_mem_strb_int;
  assign waddr = waddr_int;
  assign instructions_count = instr_counter_int;


  assign instr_counter_int = `HW_TOP.minstret_value;

  // C910 SoC
  wire [7:0] b_pad_gpio_porta;
  wire uart0_sin;
  wire jtg_tms;
  wire jtg_tdi;
  wire jtg_tdo;
  // reg jrst_b;
  // reg jclk;
  // (We shouldn't need to use jtg nor uart anyway)

  wire [39:0] retire0_pc;
  //wire [63:0] mepc;
  // wire [39:0] retire1_pc;
  // wire [39:0] retire2_pc;
  assign retire0_pc = `CPU_TOP.core0_pad_retire0_pc[39:0];
  //assign mepc = `CPU_TOP.x_ct_top_0.x_ct_core.x_ct_cp0_top.x_ct_cp0_regs.mepc_out;
  // assign retire1_pc = `CPU_TOP.core0_pad_retire1_pc[39:0];
  // assign retire2_pc = `CPU_TOP.core0_pad_retire2_pc[39:0];

  soc x_soc(
    .i_pad_clk           ( clk_i),
    .b_pad_gpio_porta    ( b_pad_gpio_porta),
    .i_pad_jtg_trst_b    ( jrst_b),
    .i_pad_jtg_tclk      ( jclk),
    .i_pad_jtg_tdi       ( jtg_tdi),
    .i_pad_jtg_tms       ( jtg_tms),
    .i_pad_uart0_sin     ( uart0_sin),
    .o_pad_jtg_tdo       ( jtg_tdo),
    .o_pad_uart0_sout    ( uart0_sout),
    .i_pad_rst_b         ( rst_ni),
    // Cascade
    .data_mem_req_soc        (data_mem_req_int           ),
    .data_mem_we_soc         (data_mem_we_int            ),
    .data_mem_addr_soc       (data_mem_addr_int          ),
    .data_mem_wdata_soc      (data_mem_wdata_int         ),
    .data_mem_strb_soc       (data_mem_strb_int          ),
    .waddr_soc               (waddr_int)
    //.data_mem_rdata_soc      (data_mem_rdata         )
  );

  logic [Width-1:0] dbg_addr_masked, dbg_relocated;
  assign dbg_addr_masked = AddrMask & (RelocateRequestUp | data_mem_addr);
  assign dbg_relocated = RelocateRequestUp | data_mem_addr;

  //
  // DPI
  //
  int sections [bit [31:0]];

  import "DPI-C" function read_elf(input string filename);
  import "DPI-C" function byte get_section(output longint address, output longint len);
  import "DPI-C" context function byte read_section(input longint address, inout byte buffer[]);
  import "DPI-C" function string Get_SRAM_ELF_object_filename();

  localparam int unsigned PreloadBufferSize = 100000000;
  initial begin // Load the binary into memory.
    $display("\t********* Wiping DRAM to 0 *********"); // Just as the c910 test bench (just in case)
    for(int i=0; i < 32'h16384; i=i+1)
    begin
      `RTL_MEM.ram0.mem[i][7:0] = 8'h0;
      `RTL_MEM.ram1.mem[i][7:0] = 8'h0;
      `RTL_MEM.ram2.mem[i][7:0] = 8'h0;
      `RTL_MEM.ram3.mem[i][7:0] = 8'h0;
      `RTL_MEM.ram4.mem[i][7:0] = 8'h0;
      `RTL_MEM.ram5.mem[i][7:0] = 8'h0;
      `RTL_MEM.ram6.mem[i][7:0] = 8'h0;
      `RTL_MEM.ram7.mem[i][7:0] = 8'h0;
      `RTL_MEM.ram8.mem[i][7:0] = 8'h0;
      `RTL_MEM.ram9.mem[i][7:0] = 8'h0;
      `RTL_MEM.ram10.mem[i][7:0] = 8'h0;
      `RTL_MEM.ram11.mem[i][7:0] = 8'h0;
      `RTL_MEM.ram12.mem[i][7:0] = 8'h0;
      `RTL_MEM.ram13.mem[i][7:0] = 8'h0;
      `RTL_MEM.ram14.mem[i][7:0] = 8'h0;
      `RTL_MEM.ram15.mem[i][7:0] = 8'h0;
    end
    $display("\t********* Checking whether to preload ELF *********");
      if (PreloadELF) begin
      automatic string binary = Get_SRAM_ELF_object_filename();
      longint section_addr, section_len;
      byte buffer[PreloadBufferSize];
      // $display("Loading RAM ELF: %s", binary);
      void'(read_elf(binary));
      while (get_section(section_addr, section_len)) begin
        automatic int num_words = (section_len+(WidthBytes-1))/WidthBytes;
        sections[section_addr/WidthBytes] = num_words;
        assert(num_words*WidthBytes <= PreloadBufferSize);
        void'(read_section(section_addr, buffer));
        
        //assert (num_words <= 4096) else $error("Too many 128-bit words for DRAM section!");
        for (int i = 0; i < num_words; i++) begin
          automatic logic [WidthBytes-1:0][7:0] word = '0;
          for (int j = 0; j < WidthBytes; j++) begin
            word[j] = buffer[i*WidthBytes+j];
            if ($isunknown(word[j]))
              $display("WARNING: Some ELF word is unknown.");
          end
          // if (|word)
          //   $display("Writing ELF word to DRAM addr %x: %x", (AddrMask&section_addr)/WidthBytes+i, word);
          
          `RTL_MEM.ram0.mem[(AddrMask&section_addr)/WidthBytes+i][7:0] = word[0];
          `RTL_MEM.ram1.mem[(AddrMask&section_addr)/WidthBytes+i][7:0] = word[1];
          `RTL_MEM.ram2.mem[(AddrMask&section_addr)/WidthBytes+i][7:0] = word[2];
          `RTL_MEM.ram3.mem[(AddrMask&section_addr)/WidthBytes+i][7:0] = word[3];
          `RTL_MEM.ram4.mem[(AddrMask&section_addr)/WidthBytes+i][7:0] = word[4];
          `RTL_MEM.ram5.mem[(AddrMask&section_addr)/WidthBytes+i][7:0] = word[5];
          `RTL_MEM.ram6.mem[(AddrMask&section_addr)/WidthBytes+i][7:0] = word[6];
          `RTL_MEM.ram7.mem[(AddrMask&section_addr)/WidthBytes+i][7:0] = word[7];
          `RTL_MEM.ram8.mem[(AddrMask&section_addr)/WidthBytes+i][7:0] = word[8];
          `RTL_MEM.ram9.mem[(AddrMask&section_addr)/WidthBytes+i][7:0] = word[9];
          `RTL_MEM.ram10.mem[(AddrMask&section_addr)/WidthBytes+i][7:0] = word[10];
          `RTL_MEM.ram11.mem[(AddrMask&section_addr)/WidthBytes+i][7:0] = word[11];
          `RTL_MEM.ram12.mem[(AddrMask&section_addr)/WidthBytes+i][7:0] = word[12];
          `RTL_MEM.ram13.mem[(AddrMask&section_addr)/WidthBytes+i][7:0] = word[13];
          `RTL_MEM.ram14.mem[(AddrMask&section_addr)/WidthBytes+i][7:0] = word[14];
          `RTL_MEM.ram15.mem[(AddrMask&section_addr)/WidthBytes+i][7:0] = word[15];
        end
      end
    end
    $display("\t********* Done writing ELF to RAM *********");
    $display("\t********* Hardcoding 0x0 to jump to bootaddr *********");
    // pwn asm -c riscv64 "li a0, 1" "slli a0, a0, 31" "jalr x0, a0"
    // 05457e0567000500
    // 35457205
    // `RTL_MEM.ram0.mem[0][7:0] = 8'h35;
    // `RTL_MEM.ram1.mem[0][7:0] = 8'h45;
    // //                slli a0, a0, 31 = len(bin(INST_OFFSET << 4))-3
    // //                            vvv
    // `RTL_MEM.ram2.mem[0][7:0] = 8'h72;
    // `RTL_MEM.ram3.mem[0][7:0] = 8'h05;
    // `RTL_MEM.ram4.mem[0][7:0] = 8'h0f;
    // `RTL_MEM.ram5.mem[0][7:0] = 8'h10;
    // `RTL_MEM.ram6.mem[0][7:0] = 8'h00;
    // `RTL_MEM.ram7.mem[0][7:0] = 8'h00;
    // `RTL_MEM.ram4.mem[0][7:0] = 8'h67;
    // `RTL_MEM.ram5.mem[0][7:0] = 8'h00;
    // `RTL_MEM.ram6.mem[0][7:0] = 8'h05;
    // `RTL_MEM.ram7.mem[0][7:0] = 8'h00;

    // Current aim: 0x00100000
    // "li a0, 1" "slli a0, a0, 20" "jalr x0, a0"
    // 0545420567000500
    `RTL_MEM.ram0.mem[0][7:0] = 8'h05;
    `RTL_MEM.ram1.mem[0][7:0] = 8'h45;
    `RTL_MEM.ram2.mem[0][7:0] = 8'h52;
    `RTL_MEM.ram3.mem[0][7:0] = 8'h05;
    `RTL_MEM.ram4.mem[0][7:0] = 8'h67;
    `RTL_MEM.ram5.mem[0][7:0] = 8'h00;
    `RTL_MEM.ram6.mem[0][7:0] = 8'h05;
    `RTL_MEM.ram7.mem[0][7:0] = 8'h00;
    
      // //Debug
      // $display("DEBUG: Big_SoC> Reading operation...");
      //   data_mem_rdata[7:0]      <= `RTL_MEM.ram0.mem[AddrMask & (RelocateRequestUp | data_mem_addr_int)][7:0];
      //   data_mem_rdata[15:8]     <= `RTL_MEM.ram1.mem[AddrMask & (RelocateRequestUp | data_mem_addr_int)][7:0];
      //   data_mem_rdata[23:16]    <= `RTL_MEM.ram2.mem[AddrMask & (RelocateRequestUp | data_mem_addr_int)][7:0];
      //   data_mem_rdata[31:24]    <= `RTL_MEM.ram3.mem[AddrMask & (RelocateRequestUp | data_mem_addr_int)][7:0];
      //   data_mem_rdata[39:32]    <= `RTL_MEM.ram4.mem[AddrMask & (RelocateRequestUp | data_mem_addr_int)][7:0];
      //   data_mem_rdata[47:40]    <= `RTL_MEM.ram5.mem[AddrMask & (RelocateRequestUp | data_mem_addr_int)][7:0];
      //   data_mem_rdata[55:48]    <= `RTL_MEM.ram6.mem[AddrMask & (RelocateRequestUp | data_mem_addr_int)][7:0];
      //   data_mem_rdata[63:56]    <= `RTL_MEM.ram7.mem[AddrMask & (RelocateRequestUp | data_mem_addr_int)][7:0];
      //   data_mem_rdata[71:64]    <= `RTL_MEM.ram8.mem[AddrMask & (RelocateRequestUp | data_mem_addr_int)][7:0];
      //   data_mem_rdata[79:72]    <= `RTL_MEM.ram9.mem[AddrMask & (RelocateRequestUp | data_mem_addr_int)][7:0];
      //   data_mem_rdata[87:80]    <= `RTL_MEM.ram10.mem[AddrMask & (RelocateRequestUp | data_mem_addr_int)][7:0];
      //   data_mem_rdata[95:88]    <= `RTL_MEM.ram11.mem[AddrMask & (RelocateRequestUp | data_mem_addr_int)][7:0];
      //   data_mem_rdata[103:96]   <= `RTL_MEM.ram12.mem[AddrMask & (RelocateRequestUp | data_mem_addr_int)][7:0];
      //   data_mem_rdata[111:104]  <= `RTL_MEM.ram13.mem[AddrMask & (RelocateRequestUp | data_mem_addr_int)][7:0];
      //   data_mem_rdata[119:112]  <= `RTL_MEM.ram14.mem[AddrMask & (RelocateRequestUp | data_mem_addr_int)][7:0];
      //   data_mem_rdata[127:120]  <= `RTL_MEM.ram15.mem[AddrMask & (RelocateRequestUp | data_mem_addr_int)][7:0];

      // $display("DEBUG: Big_SoC: Variables (non-zero): data_mem_req=%b, data_mem_we=%b, data_mem_addr=%h, data_mem_wdata=%h, data_mem_strb=%b, data_mem_rdata=%h", 
      //          data_mem_req, data_mem_we, data_mem_addr, data_mem_wdata, data_mem_strb, data_mem_rdata);
  end

  //
  //  Data
  //

  bit [39:0] prev_retire0_pc = 40'b1;

  always_ff @(posedge clk_i) begin
    //$display("Big_SoC: Retired PCs: %x %x %x", retire0_pc, retire1_pc, retire1_pc);
    if (prev_retire0_pc != retire0_pc) begin
      //$display("Big_SoC: Retired PC: %x", retire0_pc);
      prev_retire0_pc = retire0_pc;
    end
		if (data_mem_req_int) begin
      if (data_mem_we_int) begin
          data_mem_rdata <= '0;
          //$display("Big_SoC: Writing operation...");
          // No writing, we could be overwriting since soc writes to DRAM on its own
          // for (int i = 0; i < Width; i = i + 1)
          //   if (data_mem_strb_int[i]) begin
          //     case (i/8) 
          //       0: `RTL_MEM.ram0.mem[AddrMask & (RelocateRequestUp | data_mem_addr_int)][i%8] = data_mem_wdata_int[i];
          //       1: `RTL_MEM.ram1.mem[AddrMask & (RelocateRequestUp | data_mem_addr_int)][i%8] = data_mem_wdata_int[i];
          //       2: `RTL_MEM.ram2.mem[AddrMask & (RelocateRequestUp | data_mem_addr_int)][i%8] = data_mem_wdata_int[i];
          //       3: `RTL_MEM.ram3.mem[AddrMask & (RelocateRequestUp | data_mem_addr_int)][i%8] = data_mem_wdata_int[i];
          //       4: `RTL_MEM.ram4.mem[AddrMask & (RelocateRequestUp | data_mem_addr_int)][i%8] = data_mem_wdata_int[i];
          //       5: `RTL_MEM.ram5.mem[AddrMask & (RelocateRequestUp | data_mem_addr_int)][i%8] = data_mem_wdata_int[i];
          //       6: `RTL_MEM.ram6.mem[AddrMask & (RelocateRequestUp | data_mem_addr_int)][i%8] = data_mem_wdata_int[i];
          //       7: `RTL_MEM.ram7.mem[AddrMask & (RelocateRequestUp | data_mem_addr_int)][i%8] = data_mem_wdata_int[i];
          //       8: `RTL_MEM.ram8.mem[AddrMask & (RelocateRequestUp | data_mem_addr_int)][i%8] = data_mem_wdata_int[i];
          //       9: `RTL_MEM.ram9.mem[AddrMask & (RelocateRequestUp | data_mem_addr_int)][i%8] = data_mem_wdata_int[i];
          //       10: `RTL_MEM.ram10.mem[AddrMask & (RelocateRequestUp | data_mem_addr_int)][i%8] = data_mem_wdata_int[i];
          //       11: `RTL_MEM.ram11.mem[AddrMask & (RelocateRequestUp | data_mem_addr_int)][i%8] = data_mem_wdata_int[i];
          //       12: `RTL_MEM.ram12.mem[AddrMask & (RelocateRequestUp | data_mem_addr_int)][i%8] = data_mem_wdata_int[i];
          //       13: `RTL_MEM.ram13.mem[AddrMask & (RelocateRequestUp | data_mem_addr_int)][i%8] = data_mem_wdata_int[i];
          //       14: `RTL_MEM.ram14.mem[AddrMask & (RelocateRequestUp | data_mem_addr_int)][i%8] = data_mem_wdata_int[i];
          //       15: `RTL_MEM.ram15.mem[AddrMask & (RelocateRequestUp | data_mem_addr_int)][i%8] = data_mem_wdata_int[i];
          //     endcase
          //   end
      end
      else begin
        //$display("Big_SoC: Reading operation... Retired PCs: %x %x %x", retire0_pc, retire1_pc, retire1_pc);
        data_mem_rdata[7:0]      <= `RTL_MEM.ram0.mem[AddrMask & (RelocateRequestUp | data_mem_addr_int)][7:0];
        data_mem_rdata[15:8]     <= `RTL_MEM.ram1.mem[AddrMask & (RelocateRequestUp | data_mem_addr_int)][7:0];
        data_mem_rdata[23:16]    <= `RTL_MEM.ram2.mem[AddrMask & (RelocateRequestUp | data_mem_addr_int)][7:0];
        data_mem_rdata[31:24]    <= `RTL_MEM.ram3.mem[AddrMask & (RelocateRequestUp | data_mem_addr_int)][7:0];
        data_mem_rdata[39:32]    <= `RTL_MEM.ram4.mem[AddrMask & (RelocateRequestUp | data_mem_addr_int)][7:0];
        data_mem_rdata[47:40]    <= `RTL_MEM.ram5.mem[AddrMask & (RelocateRequestUp | data_mem_addr_int)][7:0];
        data_mem_rdata[55:48]    <= `RTL_MEM.ram6.mem[AddrMask & (RelocateRequestUp | data_mem_addr_int)][7:0];
        data_mem_rdata[63:56]    <= `RTL_MEM.ram7.mem[AddrMask & (RelocateRequestUp | data_mem_addr_int)][7:0];
        data_mem_rdata[71:64]    <= `RTL_MEM.ram8.mem[AddrMask & (RelocateRequestUp | data_mem_addr_int)][7:0];
        data_mem_rdata[79:72]    <= `RTL_MEM.ram9.mem[AddrMask & (RelocateRequestUp | data_mem_addr_int)][7:0];
        data_mem_rdata[87:80]    <= `RTL_MEM.ram10.mem[AddrMask & (RelocateRequestUp | data_mem_addr_int)][7:0];
        data_mem_rdata[95:88]    <= `RTL_MEM.ram11.mem[AddrMask & (RelocateRequestUp | data_mem_addr_int)][7:0];
        data_mem_rdata[103:96]   <= `RTL_MEM.ram12.mem[AddrMask & (RelocateRequestUp | data_mem_addr_int)][7:0];
        data_mem_rdata[111:104]  <= `RTL_MEM.ram13.mem[AddrMask & (RelocateRequestUp | data_mem_addr_int)][7:0];
        data_mem_rdata[119:112]  <= `RTL_MEM.ram14.mem[AddrMask & (RelocateRequestUp | data_mem_addr_int)][7:0];
        data_mem_rdata[127:120]  <= `RTL_MEM.ram15.mem[AddrMask & (RelocateRequestUp | data_mem_addr_int)][7:0];

      end
    end
    else
      data_mem_rdata <= '0;
  end

  // Debug
  logic first_display_done;

  always_ff @(posedge clk_i) begin
    if (!first_display_done) begin
      // Display on the first iteration (sanity)
      // $display("DEBUG: First iteration - Big_SoC: Variables: data_mem_req=%b, data_mem_we=%b, data_mem_addr=%h, data_mem_wdata=%h, data_mem_strb=%b, data_mem_rdata=%h", 
      //          data_mem_req, data_mem_we, data_mem_addr, data_mem_wdata, data_mem_strb, data_mem_rdata);
      first_display_done <= 1'b1;  // Set flag to indicate first display has been done
    end else if ((data_mem_req != 0) || (data_mem_we != 0) || 
                 (data_mem_addr != 0) || (data_mem_wdata != 0) || 
                 (data_mem_strb != 0) || (data_mem_rdata != 0)) begin
      // Display when any variable is not 0
      // $display("DEBUG: Big_SoC: Variables (non-zero): data_mem_req=%b, data_mem_we=%b, data_mem_addr=%h, data_mem_wdata=%h, data_mem_strb=%b, data_mem_rdata=%h", 
      //          data_mem_req, data_mem_we, data_mem_addr, data_mem_wdata, data_mem_strb, data_mem_rdata);
    end
  end

endmodule