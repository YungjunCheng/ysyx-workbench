module exu (
    input  [31:0] rs1_val,
    input  [31:0] rs2_val,
    input  [31:0] pc,
    input  [31:0] imm_i,
    input  [31:0] imm_b,
    input  [31:0] imm_j,
    input  [2:0]  funct3,
    input  [6:0]  funct7,
    input         is_op_imm,
    input         is_op,
    input         is_branch,

    output reg [31:0] alu_res,
    output reg        branch_taken,
    output [31:0] branch_target,
    output [31:0] jal_target,
    output [31:0] jalr_target
);

    wire [31:0] src1 = rs1_val;
    wire [31:0] src2 = is_op ? rs2_val : imm_i;

    //  Plan A：预计算所有结果，case 只做 MUX 选择
    //
    // wire signed [63:0] mul_ss = $signed(src1) * $signed(src2);
    // wire        [63:0] mul_uu = src1 * src2;
    // wire signed [63:0] mul_su = $signed(src1) * {1'b0, src2};
    //
    // wire div_by_zero  = (src2 == 32'b0);
    // wire div_overflow = (src1 == 32'h80000000) && (src2 == 32'hFFFFFFFF);
    //
    // always @(*) begin
    //     if (is_op && funct7[0]) begin
    //         case (funct3)
    //             3'b000: alu_res = mul_ss[31:0];
    //             3'b001: alu_res = mul_ss[63:32];
    //             3'b010: alu_res = mul_su[63:32];
    //             3'b011: alu_res = mul_uu[63:32];
    //             3'b100: alu_res = div_by_zero  ? 32'hFFFFFFFF : div_overflow ? 32'h80000000 : $signed(src1) / $signed(src2);
    //             3'b101: alu_res = div_by_zero  ? 32'hFFFFFFFF : src1 / src2;
    //             3'b110: alu_res = div_overflow ? 32'd0        : div_by_zero ? src1 : $signed(src1) % $signed(src2);
    //             3'b111: alu_res = div_by_zero  ? src1         : src1 % src2;
    //             default: alu_res = 32'b0;
    //         endcase
    //     end else begin
    //         case (funct3)
    //             3'b000: alu_res = (funct7[5]) ? (src1 - src2) : (src1 + src2);
    //             3'b001: alu_res = src1 << src2[4:0];
    //             3'b010: alu_res = ($signed(src1) < $signed(src2)) ? 32'd1 : 32'd0;
    //             3'b011: alu_res = src1 < src2 ? 32'd1 : 32'd0;
    //             3'b100: alu_res = src1 ^ src2;
    //             3'b101: alu_res = (funct7[5]) ? ($signed(src1) >> src2[4:0]) : src1 >> src2[4:0];
    //             3'b110: alu_res = src1 | src2;
    //             3'b111: alu_res = src1 & src2;
    //             default: alu_res = 32'b0;
    //         endcase
    //     end
    // end

    //  Plan B：乘法用 wire（Verilator 不支持表达式位选择），除法内联
    wire signed [63:0] mul_ss = $signed(src1) * $signed(src2);
    wire        [63:0] mul_uu = src1 * src2;
    wire signed [63:0] mul_su = $signed(src1) * {1'b0, src2};

    always @(*) begin
        if (is_op && funct7[0]) begin
            case (funct3)
                3'b000: alu_res = mul_ss[31:0];                                    // MUL
                3'b001: alu_res = mul_ss[63:32];                                   // MULH
                3'b010: alu_res = mul_su[63:32];                                   // MULHSU
                3'b011: alu_res = mul_uu[63:32];                                   // MULHU
                3'b100: alu_res = (src2 == 0)            ? 32'hFFFFFFFF :          // DIV
                                  (src1 == 32'h80000000 &&
                                   src2 == 32'hFFFFFFFF) ? 32'h80000000 :
                                  $signed(src1) / $signed(src2);
                3'b101: alu_res = (src2 == 0) ? 32'hFFFFFFFF : src1 / src2;        // DIVU
                3'b110: alu_res = (src1 == 32'h80000000 &&
                                   src2 == 32'hFFFFFFFF) ? 32'd0 :
                                  (src2 == 0) ? src1 :
                                  $signed(src1) % $signed(src2);                   // REM
                3'b111: alu_res = (src2 == 0) ? src1 : src1 % src2;                // REMU
                default: alu_res = 32'b0;
            endcase
        end else begin
            case (funct3)
                3'b000: alu_res = (is_op && funct7[5]) ? (src1 - src2) : (src1 + src2);
                3'b001: alu_res = src1 << src2[4:0];
                3'b010: alu_res = ($signed(src1) < $signed(src2)) ? 32'd1 : 32'd0;
                3'b011: alu_res = src1 < src2 ? 32'd1 : 32'd0;
                3'b100: alu_res = src1 ^ src2;
                3'b101: alu_res = (funct7[5]) ? ((src1 >> src2[4:0]) | ({32{src1[31]}} << (32 - src2[4:0]))) : src1 >> src2[4:0];
                3'b110: alu_res = src1 | src2;
                3'b111: alu_res = src1 & src2;
                default: alu_res = 32'b0;
            endcase
        end
    end

    always @(*) begin
        case (funct3)
            3'b000: branch_taken = is_branch & (rs1_val == rs2_val); 
            3'b001: branch_taken = is_branch & (rs1_val != rs2_val);
            3'b100: branch_taken = is_branch & ($signed(rs1_val) < $signed(rs2_val));
            3'b101: branch_taken = is_branch & ($signed(rs1_val) >= $signed(rs2_val));
            3'b110: branch_taken = is_branch & (rs1_val < rs2_val);
            3'b111: branch_taken = is_branch & (rs1_val >= rs2_val);
            default: branch_taken = 1'b0;
        endcase
    end

    assign branch_target = pc + imm_b;

    // ---- 跳转目标 ----
    assign jal_target  = pc + imm_j;
    assign jalr_target = (rs1_val + imm_i) & ~32'b1;

endmodule
