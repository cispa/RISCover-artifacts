/* This module instantiates the base c910 SoC and implements an adaptation of Cascade's SRAM 
 * The module enables using the SRAM's memory management on the base SoC's DRAM.
*/

`define SOC_TOP             big_soc.x_soc
`define RTL_MEM             big_soc.x_soc.x_axi_slave128.x_f_spsram_large


module big_soc#(
  parameter int Width           = 128,        // 128 bits (8 bits per ram bank)
  parameter int Depth           = 1 << 21,     // 32 MB total / 16B per word = 2^21 words
  //parameter int Depth           = 1 << 15, // 64KB for instructions; 64KB for data
  //parameter int Depth           = 1 << 19,  // 0x0000 - 0x3fff instructions ; 0x4000 - 0x7fff data
                                           // 0x00000 - 0x3ffff & 0x40000 - 0x7ffff if going byte-by-byte

  parameter bit PreloadELF = 1,
  parameter logic [63:0] RelocateRequestUp = '0,

  localparam int WidthBytes = Width >> 3,
  localparam int Aw         = $clog2(Depth),
  localparam bit [Aw-1:0] AddrMask = {Aw{1'b1}}
)(
    input wire clk_big,
    input wire rst_big,
    //C910 SOC
    //input wire [7:0] b_pad_gpio_porta,
    input wire i_pad_jtg_trst_b_ssoc,
    input wire i_pad_jtg_tclk_ssoc,
    input wire i_pad_jtg_tdi_ssoc,
    input wire i_pad_jtg_tms_ssoc,
    input wire i_pad_uart0_sin_ssoc,
    output wire o_pad_jtg_tdo_ssoc,
    output wire o_pad_uart0_sout_ssoc,
    //Signals for Cascade
    output  logic             data_mem_req,
    output  logic             data_mem_we,
    output  logic [Aw-1:0]    data_mem_addr,
    output  logic [Width-1:0] data_mem_wdata,
    output  logic [(Width/8)-1:0] data_mem_strb, //byte-wise strobe
    output  logic [Width-1:0] data_mem_rdata
);
wire [7:0] b_pad_gpio_porta;
  // Internal signals
  wire             data_mem_req_int;
  wire             data_mem_we_int;
  wire [Aw-1:0]    data_mem_addr_int;
  wire [Width-1:0] data_mem_wdata_int;
  wire [(Width/8)-1:0] data_mem_strb_int;

  // Assign internal signals to output signals
  assign data_mem_req   = data_mem_req_int;
  assign data_mem_we    = data_mem_we_int;
  assign data_mem_addr  = data_mem_addr_int;
  assign data_mem_wdata = data_mem_wdata_int;
  assign data_mem_strb  = data_mem_strb_int;
  // C910 SoC
  
  soc x_soc(
    .i_pad_clk           ( clk_big),
    .b_pad_gpio_porta    ( b_pad_gpio_porta),
    .i_pad_jtg_trst_b    ( i_pad_jtg_trst_b_ssoc),
    .i_pad_jtg_tclk      ( i_pad_jtg_tclk_ssoc),
    .i_pad_jtg_tdi       ( i_pad_jtg_tdi_ssoc),
    .i_pad_jtg_tms       ( i_pad_jtg_tms_ssoc),
    .i_pad_uart0_sin     ( i_pad_uart0_sin_ssoc),
    .o_pad_jtg_tdo       ( o_pad_jtg_tdo_ssoc),
    .o_pad_uart0_sout    ( uart0_sout_ssoc),
    .i_pad_rst_b         ( rst_big),
    // Cascade
    .data_mem_req_soc        (data_mem_req_int           ),
    .data_mem_we_soc         (data_mem_we_int            ),
    .data_mem_addr_soc       (data_mem_addr_int          ),
    .data_mem_wdata_soc      (data_mem_wdata_int         ),
    .data_mem_strb_soc       (data_mem_strb_int          )
    //.data_mem_rdata_soc      (data_mem_rdata         )
  );

  // Cascade "SRAM reimplementation"

  // logic dram_array [0:15];
  // //dram_array to access DRAM:
  // //dram_array[<ram_bank>][<mem_addr>][<bits7-0>]

  // assign dram_array[0]  = `RTL_MEM.ram0;
  // assign dram_array[1]  = `RTL_MEM.ram1;
  // assign dram_array[2]  = `RTL_MEM.ram2;
  // assign dram_array[3]  = `RTL_MEM.ram3;
  // assign dram_array[4]  = `RTL_MEM.ram4;
  // assign dram_array[5]  = `RTL_MEM.ram5;
  // assign dram_array[6]  = `RTL_MEM.ram6;
  // assign dram_array[7]  = `RTL_MEM.ram7;
  // assign dram_array[8]  = `RTL_MEM.ram8;
  // assign dram_array[9]  = `RTL_MEM.ram9;
  // assign dram_array[10] = `RTL_MEM.ram10;
  // assign dram_array[11] = `RTL_MEM.ram11;
  // assign dram_array[12] = `RTL_MEM.ram12;
  // assign dram_array[13] = `RTL_MEM.ram13;
  // assign dram_array[14] = `RTL_MEM.ram14;
  // assign dram_array[15] = `RTL_MEM.ram15;

//     sram_c910 #(
//     .Width(32), //Access 4 banks at once -> 32-bit width
//     .Depth(1 << 15), // 64 x 2 KB
//     .RelocateRequestUp(64'h10000000) // 80000000 >> 3
//     ) sram_dram (
//     .clk_i,
//     .rst_ni,

//     .req_i(instr_mem_req),
//     .write_i(instr_mem_we),
//     .addr_i(instr_mem_addr), // 32-bit words
//     .wdata_i(instr_mem_wdata),
//     .wmask_i(instr_mem_strb),
//     .rdata_o(instr_mem_rdata)
//   );
   
  //logic [Width-1:0]    mem [bit [31:0]];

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
    // if (PreloadELF) begin
    //   automatic string binary = Get_SRAM_ELF_object_filename();
    //   longint section_addr, section_len;
    //   int section_count = -1; // removeme
    //   byte buffer[PreloadBufferSize];
    //   $display("Loading RAM ELF: %s", binary);
    //   void'(read_elf(binary));
    //   while (get_section(section_addr, section_len)) begin
    //     automatic int num_words = (section_len+(WidthBytes-1))/WidthBytes;
    //     sections[section_addr/WidthBytes] = num_words;
    //     assert(num_words*WidthBytes <= PreloadBufferSize);
    //     void'(read_section(section_addr, buffer));
    //     section_count += 1; // removeme
    //       if(section_count == 1) section_addr += 32'h4000; // removeme
    //     $display("DEBUG> Section count %x: Section addr raw %x: Section addr %x", section_count, section_addr, (AddrMask&section_addr)/WidthBytes);
        
    //     assert (num_words < 4096) else $error("Too many 128-bit words for DRAM section!");
    //     for (int i = 0; i < num_words; i++) begin
    //       automatic logic [WidthBytes-1:0][7:0] word = '0;
    //       for (int j = 0; j < WidthBytes; j++) begin
    //         word[j] = buffer[i*WidthBytes+j];
    //         if ($isunknown(word[j]))
    //           $display("WARNING: Some ELF word is unknown.");
    //       end
    //       if (|word)
    //         $display("Writing ELF word to DRAM addr %x: %x", (AddrMask&section_addr)/WidthBytes+i, word);
    //       //mem[(AddrMask&section_addr)/WidthBytes+i] = word;
          
    //       //Access to DRAM banks
    //       // for (int j = 0; j < WidthBytes; j++) begin
    //       //   dram_array[j].mem[(AddrMask&section_addr)/WidthBytes+i] = word[j];
    //       // end
    //       `RTL_MEM.ram0.mem[(AddrMask&section_addr)/WidthBytes+i][7:0] = word[0];
    //       `RTL_MEM.ram1.mem[(AddrMask&section_addr)/WidthBytes+i][7:0] = word[1];
    //       `RTL_MEM.ram2.mem[(AddrMask&section_addr)/WidthBytes+i][7:0] = word[2];
    //       `RTL_MEM.ram3.mem[(AddrMask&section_addr)/WidthBytes+i][7:0] = word[3];
    //       `RTL_MEM.ram4.mem[(AddrMask&section_addr)/WidthBytes+i][7:0] = word[4];
    //       `RTL_MEM.ram5.mem[(AddrMask&section_addr)/WidthBytes+i][7:0] = word[5];
    //       `RTL_MEM.ram6.mem[(AddrMask&section_addr)/WidthBytes+i][7:0] = word[6];
    //       `RTL_MEM.ram7.mem[(AddrMask&section_addr)/WidthBytes+i][7:0] = word[7];
    //       `RTL_MEM.ram8.mem[(AddrMask&section_addr)/WidthBytes+i][7:0] = word[8];
    //       `RTL_MEM.ram9.mem[(AddrMask&section_addr)/WidthBytes+i][7:0] = word[9];
    //       `RTL_MEM.ram10.mem[(AddrMask&section_addr)/WidthBytes+i][7:0] = word[10];
    //       `RTL_MEM.ram11.mem[(AddrMask&section_addr)/WidthBytes+i][7:0] = word[11];
    //       `RTL_MEM.ram12.mem[(AddrMask&section_addr)/WidthBytes+i][7:0] = word[12];
    //       `RTL_MEM.ram13.mem[(AddrMask&section_addr)/WidthBytes+i][7:0] = word[13];
    //       `RTL_MEM.ram14.mem[(AddrMask&section_addr)/WidthBytes+i][7:0] = word[14];
    //       `RTL_MEM.ram15.mem[(AddrMask&section_addr)/WidthBytes+i][7:0] = word[15];
          
    //       // $display("mem[0x%x]= %x", (AddrMask&section_addr)/WidthBytes+i, mem[(AddrMask&section_addr)/WidthBytes+i]);
    //     end
    //   end
      if (PreloadELF) begin
      automatic string binary = Get_SRAM_ELF_object_filename();
      longint section_addr, section_len;
      byte buffer[PreloadBufferSize];
      $display("Loading RAM ELF: %s", binary);
      void'(read_elf(binary));
      while (get_section(section_addr, section_len)) begin
        automatic int num_words = (section_len+(WidthBytes-1))/WidthBytes;
        sections[section_addr/WidthBytes] = num_words;
        assert(num_words*WidthBytes <= PreloadBufferSize);
        void'(read_section(section_addr, buffer));
        
        assert (num_words <= 4096) else $error("Too many 128-bit words for DRAM section!");
        for (int i = 0; i < num_words; i++) begin
          automatic logic [WidthBytes-1:0][7:0] word = '0;
          for (int j = 0; j < WidthBytes; j++) begin
            word[j] = buffer[i*WidthBytes+j];
            if ($isunknown(word[j]))
              $display("WARNING: Some ELF word is unknown.");
          end
          if (|word)
            $display("Writing ELF word to DRAM addr %x: %x", (AddrMask&section_addr)/WidthBytes+i, word);
          
          //Access to DRAM banks
          // for (int j = 0; j < WidthBytes; j++) begin
          //   dram_array[j].mem[(AddrMask&section_addr)/WidthBytes+i] = word[j];
          // end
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
    $display("********* Done writing ELF to RAM *********");
  end

  //
  //  Data
  //

  always_ff @(posedge clk_big) begin
		if (data_mem_req_int) begin
      if (data_mem_we_int) begin
          data_mem_rdata <= '0;
          for (int i = 0; i < Width; i = i + 1)
            // if (wmask_i[i])
              // dram_array[i/8].mem[AddrMask & (RelocateRequestUp | addr_i)][i%8] = wdata_i[i];
            if (data_mem_strb_int[i]) begin
              // Using this horrible switch-case for the moment
              // TODO make this prettier / fix the dram_array approach
              case (i/8) 
                0: `RTL_MEM.ram0.mem[AddrMask & (RelocateRequestUp | data_mem_addr_int)][i%8] = data_mem_wdata_int[i];
                1: `RTL_MEM.ram1.mem[AddrMask & (RelocateRequestUp | data_mem_addr_int)][i%8] = data_mem_wdata_int[i];
                2: `RTL_MEM.ram2.mem[AddrMask & (RelocateRequestUp | data_mem_addr_int)][i%8] = data_mem_wdata_int[i];
                3: `RTL_MEM.ram3.mem[AddrMask & (RelocateRequestUp | data_mem_addr_int)][i%8] = data_mem_wdata_int[i];
                4: `RTL_MEM.ram4.mem[AddrMask & (RelocateRequestUp | data_mem_addr_int)][i%8] = data_mem_wdata_int[i];
                5: `RTL_MEM.ram5.mem[AddrMask & (RelocateRequestUp | data_mem_addr_int)][i%8] = data_mem_wdata_int[i];
                6: `RTL_MEM.ram6.mem[AddrMask & (RelocateRequestUp | data_mem_addr_int)][i%8] = data_mem_wdata_int[i];
                7: `RTL_MEM.ram7.mem[AddrMask & (RelocateRequestUp | data_mem_addr_int)][i%8] = data_mem_wdata_int[i];
                8: `RTL_MEM.ram8.mem[AddrMask & (RelocateRequestUp | data_mem_addr_int)][i%8] = data_mem_wdata_int[i];
                9: `RTL_MEM.ram9.mem[AddrMask & (RelocateRequestUp | data_mem_addr_int)][i%8] = data_mem_wdata_int[i];
                10: `RTL_MEM.ram10.mem[AddrMask & (RelocateRequestUp | data_mem_addr_int)][i%8] = data_mem_wdata_int[i];
                11: `RTL_MEM.ram11.mem[AddrMask & (RelocateRequestUp | data_mem_addr_int)][i%8] = data_mem_wdata_int[i];
                12: `RTL_MEM.ram12.mem[AddrMask & (RelocateRequestUp | data_mem_addr_int)][i%8] = data_mem_wdata_int[i];
                13: `RTL_MEM.ram13.mem[AddrMask & (RelocateRequestUp | data_mem_addr_int)][i%8] = data_mem_wdata_int[i];
                14: `RTL_MEM.ram14.mem[AddrMask & (RelocateRequestUp | data_mem_addr_int)][i%8] = data_mem_wdata_int[i];
                15: `RTL_MEM.ram15.mem[AddrMask & (RelocateRequestUp | data_mem_addr_int)][i%8] = data_mem_wdata_int[i];
              endcase
            end
      end
      else begin
        // for(int i = 0; i < 16; i = i + 1) begin
        //   // // if (dram_array[i].exists(AddrMask & (RelocateRequestUp | addr_i))) begin
        //   // if (dram_array[i][AddrMask & (RelocateRequestUp | addr_i)]) begin
        //   //   rdata_o[8*i+7:8*i] <= dram_array[i][AddrMask & (RelocateRequestUp | addr_i)];
        //   //   // $display("INFO: Memory known at address %h.", AddrMask & (RelocateRequestUp | addr_i));
        //   // end
        //   // else begin
        //   //   rdata_o[8*i+7:8*i] <= 0;
        //   //   // $display("WARNING: Memory unknown at address %h.", AddrMask & (RelocateRequestUp | addr_i));
        //   // end
        //   rdata_o[8*i+7:8*i] <= dram_array[i].mem[AddrMask & (RelocateRequestUp | addr_i)];
        // end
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
endmodule