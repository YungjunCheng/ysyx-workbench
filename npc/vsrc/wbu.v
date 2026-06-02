module wbu (
    input  [31:0] pc,
    input  [31:0] jalr_target,
    input  [31:0] jal_target,
    input  [31:0] branch_target,
    input         branch_taken,
    input  [31:0] alu_res,
    input  [31:0] imm_u,
    input  [31:0] load_data,
    input         is_jal,
    input         is_jalr,
    input         is_lui,
    input         is_auipc,
    input         is_load,
    input         is_branch,

    output [31:0] wb_data,
    output [31:0] next_pc
);

    wire [31:0] pc_plus4 = pc + 32'd4;

    // ---- 写回数据选择 ----
    assign wb_data = is_lui   ? imm_u :
                     is_auipc ? (pc + imm_u) :
                     (is_jal | is_jalr) ? pc_plus4 :
                     is_load  ? load_data :
                                alu_res;

    // ---- 下一条 PC 选择 ----
    assign next_pc = is_jal                     ? jal_target :
                     is_jalr                    ? jalr_target :
                     (is_branch & branch_taken) ? branch_target :
                                                  pc_plus4;

endmodule
