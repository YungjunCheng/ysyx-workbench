module ifu (                                                                                                                                                                                                                                                                              
  input         clk, 
  input         rst,
  input  [31:0] next_pc,
  output [31:0] pc,
  output reg [31:0] inst
);

import "DPI-C" function int pmem_read(input int raddr);
  
reg [31:0] pc_r;
  
always @(posedge clk) begin
  if (rst) begin
    pc_r <= 32'h8000_0000;
  end else begin
    pc_r <= next_pc;
  end
end
    
assign pc = pc_r;
    
always @(*) begin
  inst = pmem_read(pc_r);
end 
  
endmodule

