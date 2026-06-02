module idu (
    input  [31:0] inst,

    // 寄存器索引
    output [4:0]  rd_idx,
    output [4:0]  rs1_idx,
    output [4:0]  rs2_idx,

    // 立即数（已符号扩展到 32 位）
    output [31:0] imm_i,   // I-type: addi/lw/jalr
    output [31:0] imm_s,   // S-type: sw/sb
    output [31:0] imm_b,   // B-type: beq/bne/...
    output [31:0] imm_u,   // U-type: lui/auipc
    output [31:0] imm_j,   // J-type: jal

    // 功能码
    output [2:0]  funct3,
    output [6:0]  funct7,

    // 控制信号：当前指令类型
    output        is_op_imm,  // addi/slti/xori/...
    output        is_op,      // add/sub/sll/...
    output        is_lui,
    output        is_auipc,
    output        is_jal,
    output        is_jalr,
    output        is_branch,  // beq/bne/blt/bge/...
    output        is_load,    // lw/lb/lbu/...
    output        is_store,   // sw/sb
    output        is_ebreak
);

// ---- 提取 opcode ----
wire [6:0] opcode = inst[6:0];

// ---- 提取寄存器索引 ----
assign rd_idx  = inst[11:7];
assign rs1_idx = inst[19:15];
assign rs2_idx = inst[24:20];

// ---- 提取功能码 ----
assign funct3 = inst[14:12];
assign funct7 = inst[31:25];

// ---- I-type 立即数 ----
// inst[31:20] 是 12 位立即数，需要符号扩展到 32 位
wire [11:0] imm12_i = inst[31:20];
assign imm_i = {{20{imm12_i[11]}}, imm12_i};

// ---- S-type 立即数 ----
// 高 7 位在 inst[31:25]，低 5 位在 inst[11:7]
wire [11:0] imm12_s = {inst[31:25], inst[11:7]};
assign imm_s = {{20{imm12_s[11]}}, imm12_s};

// ---- B-type 立即数 ----
// 最复杂：{inst[31], inst[7], inst[30:25], inst[11:8], 1'b0}
wire [12:0] imm13_b = {inst[31], inst[7], inst[30:25], inst[11:8], 1'b0};
assign imm_b = {{19{imm13_b[12]}}, imm13_b};

// ---- U-type 立即数 ----
// 高 20 位直接取，低 12 位补 0
assign imm_u = {inst[31:12], 12'b0};

// ---- J-type 立即数 ----
wire [20:0] imm21_j = {inst[31], inst[19:12], inst[20], inst[30:21], 1'b0};
assign imm_j = {{11{imm21_j[20]}}, imm21_j};

// ---- 指令类型判断 ----
assign is_op_imm = (opcode == 7'b0010011);
assign is_op     = (opcode == 7'b0110011);
assign is_lui    = (opcode == 7'b0110111);
assign is_auipc  = (opcode == 7'b0010111);
assign is_jal    = (opcode == 7'b1101111);
assign is_jalr   = (opcode == 7'b1100111) && (funct3 == 3'b000);
assign is_branch = (opcode == 7'b1100011);
assign is_load   = (opcode == 7'b0000011);
assign is_store  = (opcode == 7'b0100011);
assign is_ebreak = (inst == 32'h0010_0073);

endmodule
