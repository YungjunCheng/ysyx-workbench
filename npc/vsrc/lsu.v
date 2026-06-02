module lsu (
    input         clk,
    input         rst,
    input         mem_valid,
    input         mem_wen,
    input  [31:0] rs1_val,
    input  [31:0] rs2_val,
    input  [31:0] imm_i,
    input  [31:0] imm_s,
    input  [2:0]  funct3,

    output [31:0] load_data
);

import "DPI-C" function int pmem_read(input int addr);
import "DPI-C" function void pmem_write(input int waddr, input int wdata, input byte wmask);

wire [31:0] load_addr  = rs1_val + imm_i;
wire [31:0] store_addr = rs1_val + imm_s;

// Store 需要根据地址偏移调整数据位置和掩码
wire [1:0] store_byte_off = store_addr[1:0];

// sb: 将数据移到正确的字节位置，掩码也相应移位
wire [31:0] sb_data = rs2_val << (store_byte_off * 8);
wire [7:0]  sb_mask = 8'b00000001 << store_byte_off;

// sh: 将数据移到正确的半字位置，掩码也相应移位
wire [31:0] sh_data = rs2_val << (store_addr[1] * 16);
wire [7:0]  sh_mask = store_addr[1] ? 8'b00001100 : 8'b00000011;

always @(posedge clk) begin
    if (mem_valid & mem_wen) begin
       case (funct3)
           3'b010: pmem_write(store_addr, rs2_val, 8'b00001111);  // sw
           3'b001: pmem_write(store_addr, sh_data, sh_mask);      // sh
           3'b000: pmem_write(store_addr, sb_data, sb_mask);      // sb
           default: ;
        endcase
    end
end

wire [31:0] raw = pmem_read(load_addr);
wire [1:0]  byte_off = load_addr[1:0];

// 字节选择器：根据地址偏移选择正确的字节
wire [7:0] sel_byte = (byte_off == 2'b00) ? raw[7:0] :
                      (byte_off == 2'b01) ? raw[15:8] :
                      (byte_off == 2'b10) ? raw[23:16] :
                                            raw[31:24];

// 半字选择器：根据地址偏移选择正确的半字
wire [15:0] sel_half = load_addr[1] ? raw[31:16] : raw[15:0];

assign load_data = mem_valid ? (
    (funct3 == 3'b010) ? raw :
    (funct3 == 3'b000) ? {{24{sel_byte[7]}},  sel_byte} :  // lb
    (funct3 == 3'b100) ? {24'b0,              sel_byte} :  // lbu
    (funct3 == 3'b001) ? {{16{sel_half[15]}}, sel_half} : // lh
    (funct3 == 3'b101) ? {16'b0,              sel_half} :  // lhu
    32'b0
) : 32'b0;

endmodule
