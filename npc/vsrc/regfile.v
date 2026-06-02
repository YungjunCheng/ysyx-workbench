module regfile #(
  parameter ADDR_WIDTH = 5,
  parameter DATA_WIDTH = 32
) (
  input                       clk,

  input                       wen,
  input  [ADDR_WIDTH-1:0]     waddr,
  input  [DATA_WIDTH-1:0]     wdata,

  input  [ADDR_WIDTH-1:0]     raddr1,
  output [DATA_WIDTH-1:0]     rdata1,
  input  [ADDR_WIDTH-1:0]     raddr2,

  output [DATA_WIDTH-1:0]     rdata2,
  input  [ADDR_WIDTH-1:0]     raddr3,
  output [DATA_WIDTH-1:0]     rdata3
);

  reg [DATA_WIDTH-1:0] rf [0:(1<<ADDR_WIDTH)-1];

  // 写：禁止写 x0
  always @(posedge clk) begin
    if (wen && (waddr != {ADDR_WIDTH{1'b0}})) begin
      rf[waddr] <= wdata;
    end
  end

  // 读：x0 恒为 0
  assign rdata1 = (raddr1 == {ADDR_WIDTH{1'b0}}) ? {DATA_WIDTH{1'b0}} : rf[raddr1];
  assign rdata2 = (raddr2 == {ADDR_WIDTH{1'b0}}) ? {DATA_WIDTH{1'b0}} : rf[raddr2];
  assign rdata3 = (raddr3 == {ADDR_WIDTH{1'b0}}) ? {DATA_WIDTH{1'b0}} : rf[raddr3];

endmodule
