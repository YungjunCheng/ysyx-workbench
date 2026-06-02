module top(
    input         clk,
    input         rst,
    output [31:0] pc
);

    // ---- IFU → IDU ----
    wire [31:0] inst;

    // ---- IDU → EXU / RegFile / LSU / WBU ----
    wire [4:0]  rd_idx, rs1_idx, rs2_idx;
    wire [31:0] imm_i, imm_s, imm_b, imm_u, imm_j;
    wire [2:0]  funct3;
    wire [6:0]  funct7;
    wire        is_op_imm, is_op, is_lui, is_auipc;
    wire        is_jal, is_jalr, is_branch, is_load, is_store;
    wire        is_ebreak;

    // ---- RegFile → EXU ----
    wire [31:0] rs1_val, rs2_val;

    // ---- EXU → WBU ----
    wire [31:0] alu_res;
    wire        branch_taken;
    wire [31:0] branch_target, jal_target, jalr_target;

    // ---- LSU → WBU ----
    wire [31:0] load_data;

    // ---- WBU → RegFile / IFU ----
    wire [31:0] wb_data;
    wire [31:0] next_pc;

    // ---- 写使能：哪些指令需要写寄存器 ----
    wire reg_write = is_op_imm | is_op | is_lui | is_auipc
                     | is_jal | is_jalr | is_load;

    // ---- 访存使能 ----
    wire mem_valid = (is_load | is_store) & ~rst;
    wire mem_wen   = is_store & ~rst;

    // ---- IFU：取指 ----
    ifu u_ifu (
        .clk     (clk),
        .rst     (rst),
        .next_pc (next_pc),
        .pc      (pc),
        .inst    (inst)
    );

    // ---- IDU：译码 ----
    idu u_idu (
        .inst      (inst),
        .rd_idx    (rd_idx),
        .rs1_idx   (rs1_idx),
        .rs2_idx   (rs2_idx),
        .imm_i     (imm_i),
        .imm_s     (imm_s),
        .imm_b     (imm_b),
        .imm_u     (imm_u),
        .imm_j     (imm_j),
        .funct3    (funct3),
        .funct7    (funct7),
        .is_op_imm (is_op_imm),
        .is_op     (is_op),
        .is_lui    (is_lui),
        .is_auipc  (is_auipc),
        .is_jal    (is_jal),
        .is_jalr   (is_jalr),
        .is_branch (is_branch),
        .is_load   (is_load),
        .is_store  (is_store),
        .is_ebreak (is_ebreak)
    );

    // ---- RegFile：寄存器堆 ----
    regfile #(
        .ADDR_WIDTH(5),
        .DATA_WIDTH(32)
    ) u_regfile (
        .clk   (clk),
        .wen   (reg_write),
        .waddr (rd_idx),
        .wdata (wb_data),
        .raddr1(rs1_idx),
        .rdata1(rs1_val),
        .raddr2(rs2_idx),
        .rdata2(rs2_val),
        .raddr3(5'd0),
        .rdata3()
    );

    // ---- EXU：执行 ----
    exu u_exu (
        .rs1_val      (rs1_val),
        .rs2_val      (rs2_val),
        .pc           (pc),
        .imm_i        (imm_i),
        .imm_b        (imm_b),
        .imm_j        (imm_j),
        .funct3       (funct3),
        .funct7       (funct7),
        .is_op_imm    (is_op_imm),
        .is_op        (is_op),
        .is_branch    (is_branch),
        .alu_res      (alu_res),
        .branch_taken (branch_taken),
        .branch_target(branch_target),
        .jal_target   (jal_target),
        .jalr_target  (jalr_target)
    );

    // ---- LSU：访存 ----
    lsu u_lsu (
        .clk        (clk),
        .rst        (rst),
        .mem_valid  (mem_valid),
        .mem_wen    (mem_wen),
        .rs1_val    (rs1_val),
        .rs2_val    (rs2_val),
        .imm_i      (imm_i),
        .imm_s      (imm_s),
        .funct3     (funct3),
        .load_data  (load_data)
    );

    // ---- WBU：写回 ----
    wbu u_wbu (
        .pc           (pc),
        .jalr_target  (jalr_target),
        .jal_target   (jal_target),
        .branch_target(branch_target),
        .branch_taken (branch_taken),
        .alu_res      (alu_res),
        .imm_u        (imm_u),
        .load_data    (load_data),
        .is_jal       (is_jal),
        .is_jalr      (is_jalr),
        .is_lui       (is_lui),
        .is_auipc     (is_auipc),
        .is_load      (is_load),
        .is_branch    (is_branch),
        .wb_data      (wb_data),
        .next_pc      (next_pc)
    );

    // ---- ebreak：通知仿真结束 ----
    import "DPI-C" function void ebreak(input int pc, input int code);

    // ---- itrace：指令追踪回调 ----
    import "DPI-C" function void npc_itrace(input int pc, input int inst, input int rs1_val);

    always @(posedge clk) begin
        if (!rst) begin
            npc_itrace(pc, inst, rs1_val);
        end
        if (!rst && is_ebreak) begin
            ebreak(pc, 32'd0);
        end
    end

    // ---- DPI-C 导出：允许 C++ 读取寄存器 ----
    function int npc_reg_read(input int idx);
        begin
            if (idx <= 0) begin
                npc_reg_read = 0;
            end else if (idx >= 32) begin
                npc_reg_read = 0;
            end else begin
                npc_reg_read = u_regfile.rf[idx];
            end
        end
    endfunction
    export "DPI-C" function npc_reg_read;

endmodule
