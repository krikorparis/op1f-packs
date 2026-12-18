.text
.global start
start:
  SP.H = 0x0080; SP.L = 0xFF00;
  R0 = SYSCFG; BITSET (R0, 1); SYSCFG = R0; CSYNC;
  P0.H = 0x0070; P0.L = 0; P1 = P0; I0 = P0; L0 = 0; R5 = P0; R1 = 5; R2 = 7; R0 = 3;
  R6 = CYCLES;
  R7 = R6;
  CC = R1 < R0; IF CC JUMP lab1;
lab1:
  CC = R1 < R0; IF CC JUMP lab2;
lab2:
  CC = R1 < R0; IF CC JUMP lab3;
lab3:
  CC = R1 < R0; IF CC JUMP lab4;
lab4:
  CC = R1 < R0; IF CC JUMP lab5;
lab5:
  CC = R1 < R0; IF CC JUMP lab6;
lab6:
  CC = R1 < R0; IF CC JUMP lab7;
lab7:
  CC = R1 < R0; IF CC JUMP lab8;
lab8:
  CC = R1 < R0; IF CC JUMP lab9;
lab9:
  CC = R1 < R0; IF CC JUMP lab10;
lab10:
  CC = R1 < R0; IF CC JUMP lab11;
lab11:
  CC = R1 < R0; IF CC JUMP lab12;
lab12:
  CC = R1 < R0; IF CC JUMP lab13;
lab13:
  CC = R1 < R0; IF CC JUMP lab14;
lab14:
  CC = R1 < R0; IF CC JUMP lab15;
lab15:
  CC = R1 < R0; IF CC JUMP lab16;
lab16:
  CC = R1 < R0; IF CC JUMP lab17;
lab17:
  CC = R1 < R0; IF CC JUMP lab18;
lab18:
  CC = R1 < R0; IF CC JUMP lab19;
lab19:
  CC = R1 < R0; IF CC JUMP lab20;
lab20:
  CC = R1 < R0; IF CC JUMP lab21;
lab21:
  CC = R1 < R0; IF CC JUMP lab22;
lab22:
  CC = R1 < R0; IF CC JUMP lab23;
lab23:
  CC = R1 < R0; IF CC JUMP lab24;
lab24:
  CC = R1 < R0; IF CC JUMP lab25;
lab25:
  CC = R1 < R0; IF CC JUMP lab26;
lab26:
  CC = R1 < R0; IF CC JUMP lab27;
lab27:
  CC = R1 < R0; IF CC JUMP lab28;
lab28:
  CC = R1 < R0; IF CC JUMP lab29;
lab29:
  CC = R1 < R0; IF CC JUMP lab30;
lab30:
  CC = R1 < R0; IF CC JUMP lab31;
lab31:
  CC = R1 < R0; IF CC JUMP lab32;
lab32:
  CC = R1 < R0; IF CC JUMP lab33;
lab33:
  CC = R1 < R0; IF CC JUMP lab34;
lab34:
  CC = R1 < R0; IF CC JUMP lab35;
lab35:
  CC = R1 < R0; IF CC JUMP lab36;
lab36:
  CC = R1 < R0; IF CC JUMP lab37;
lab37:
  CC = R1 < R0; IF CC JUMP lab38;
lab38:
  CC = R1 < R0; IF CC JUMP lab39;
lab39:
  CC = R1 < R0; IF CC JUMP lab40;
lab40:
  CC = R1 < R0; IF CC JUMP lab41;
lab41:
  CC = R1 < R0; IF CC JUMP lab42;
lab42:
  CC = R1 < R0; IF CC JUMP lab43;
lab43:
  CC = R1 < R0; IF CC JUMP lab44;
lab44:
  CC = R1 < R0; IF CC JUMP lab45;
lab45:
  CC = R1 < R0; IF CC JUMP lab46;
lab46:
  CC = R1 < R0; IF CC JUMP lab47;
lab47:
  CC = R1 < R0; IF CC JUMP lab48;
lab48:
  CC = R1 < R0; IF CC JUMP lab49;
lab49:
  CC = R1 < R0; IF CC JUMP lab50;
lab50:
  R6 = CYCLES;
  R3 = R6 - R7;
  R0 = R3;
  DBG R0;
  R0 = 3; R1 = 5;
  R6 = CYCLES;
  R7 = R6;
  CC = R1 < R0; IF CC JUMP lab51 (BP);
lab51:
  CC = R1 < R0; IF CC JUMP lab52 (BP);
lab52:
  CC = R1 < R0; IF CC JUMP lab53 (BP);
lab53:
  CC = R1 < R0; IF CC JUMP lab54 (BP);
lab54:
  CC = R1 < R0; IF CC JUMP lab55 (BP);
lab55:
  CC = R1 < R0; IF CC JUMP lab56 (BP);
lab56:
  CC = R1 < R0; IF CC JUMP lab57 (BP);
lab57:
  CC = R1 < R0; IF CC JUMP lab58 (BP);
lab58:
  CC = R1 < R0; IF CC JUMP lab59 (BP);
lab59:
  CC = R1 < R0; IF CC JUMP lab60 (BP);
lab60:
  CC = R1 < R0; IF CC JUMP lab61 (BP);
lab61:
  CC = R1 < R0; IF CC JUMP lab62 (BP);
lab62:
  CC = R1 < R0; IF CC JUMP lab63 (BP);
lab63:
  CC = R1 < R0; IF CC JUMP lab64 (BP);
lab64:
  CC = R1 < R0; IF CC JUMP lab65 (BP);
lab65:
  CC = R1 < R0; IF CC JUMP lab66 (BP);
lab66:
  CC = R1 < R0; IF CC JUMP lab67 (BP);
lab67:
  CC = R1 < R0; IF CC JUMP lab68 (BP);
lab68:
  CC = R1 < R0; IF CC JUMP lab69 (BP);
lab69:
  CC = R1 < R0; IF CC JUMP lab70 (BP);
lab70:
  CC = R1 < R0; IF CC JUMP lab71 (BP);
lab71:
  CC = R1 < R0; IF CC JUMP lab72 (BP);
lab72:
  CC = R1 < R0; IF CC JUMP lab73 (BP);
lab73:
  CC = R1 < R0; IF CC JUMP lab74 (BP);
lab74:
  CC = R1 < R0; IF CC JUMP lab75 (BP);
lab75:
  CC = R1 < R0; IF CC JUMP lab76 (BP);
lab76:
  CC = R1 < R0; IF CC JUMP lab77 (BP);
lab77:
  CC = R1 < R0; IF CC JUMP lab78 (BP);
lab78:
  CC = R1 < R0; IF CC JUMP lab79 (BP);
lab79:
  CC = R1 < R0; IF CC JUMP lab80 (BP);
lab80:
  CC = R1 < R0; IF CC JUMP lab81 (BP);
lab81:
  CC = R1 < R0; IF CC JUMP lab82 (BP);
lab82:
  CC = R1 < R0; IF CC JUMP lab83 (BP);
lab83:
  CC = R1 < R0; IF CC JUMP lab84 (BP);
lab84:
  CC = R1 < R0; IF CC JUMP lab85 (BP);
lab85:
  CC = R1 < R0; IF CC JUMP lab86 (BP);
lab86:
  CC = R1 < R0; IF CC JUMP lab87 (BP);
lab87:
  CC = R1 < R0; IF CC JUMP lab88 (BP);
lab88:
  CC = R1 < R0; IF CC JUMP lab89 (BP);
lab89:
  CC = R1 < R0; IF CC JUMP lab90 (BP);
lab90:
  CC = R1 < R0; IF CC JUMP lab91 (BP);
lab91:
  CC = R1 < R0; IF CC JUMP lab92 (BP);
lab92:
  CC = R1 < R0; IF CC JUMP lab93 (BP);
lab93:
  CC = R1 < R0; IF CC JUMP lab94 (BP);
lab94:
  CC = R1 < R0; IF CC JUMP lab95 (BP);
lab95:
  CC = R1 < R0; IF CC JUMP lab96 (BP);
lab96:
  CC = R1 < R0; IF CC JUMP lab97 (BP);
lab97:
  CC = R1 < R0; IF CC JUMP lab98 (BP);
lab98:
  CC = R1 < R0; IF CC JUMP lab99 (BP);
lab99:
  CC = R1 < R0; IF CC JUMP lab100 (BP);
lab100:
  R6 = CYCLES;
  R3 = R6 - R7;
  R0 = R3;
  DBG R0;
  R0 = 3; R1 = 5;
  R6 = CYCLES;
  R7 = R6;
  CC = R0 < R1; IF CC JUMP lab101 (BP);
lab101:
  CC = R0 < R1; IF CC JUMP lab102 (BP);
lab102:
  CC = R0 < R1; IF CC JUMP lab103 (BP);
lab103:
  CC = R0 < R1; IF CC JUMP lab104 (BP);
lab104:
  CC = R0 < R1; IF CC JUMP lab105 (BP);
lab105:
  CC = R0 < R1; IF CC JUMP lab106 (BP);
lab106:
  CC = R0 < R1; IF CC JUMP lab107 (BP);
lab107:
  CC = R0 < R1; IF CC JUMP lab108 (BP);
lab108:
  CC = R0 < R1; IF CC JUMP lab109 (BP);
lab109:
  CC = R0 < R1; IF CC JUMP lab110 (BP);
lab110:
  CC = R0 < R1; IF CC JUMP lab111 (BP);
lab111:
  CC = R0 < R1; IF CC JUMP lab112 (BP);
lab112:
  CC = R0 < R1; IF CC JUMP lab113 (BP);
lab113:
  CC = R0 < R1; IF CC JUMP lab114 (BP);
lab114:
  CC = R0 < R1; IF CC JUMP lab115 (BP);
lab115:
  CC = R0 < R1; IF CC JUMP lab116 (BP);
lab116:
  CC = R0 < R1; IF CC JUMP lab117 (BP);
lab117:
  CC = R0 < R1; IF CC JUMP lab118 (BP);
lab118:
  CC = R0 < R1; IF CC JUMP lab119 (BP);
lab119:
  CC = R0 < R1; IF CC JUMP lab120 (BP);
lab120:
  CC = R0 < R1; IF CC JUMP lab121 (BP);
lab121:
  CC = R0 < R1; IF CC JUMP lab122 (BP);
lab122:
  CC = R0 < R1; IF CC JUMP lab123 (BP);
lab123:
  CC = R0 < R1; IF CC JUMP lab124 (BP);
lab124:
  CC = R0 < R1; IF CC JUMP lab125 (BP);
lab125:
  CC = R0 < R1; IF CC JUMP lab126 (BP);
lab126:
  CC = R0 < R1; IF CC JUMP lab127 (BP);
lab127:
  CC = R0 < R1; IF CC JUMP lab128 (BP);
lab128:
  CC = R0 < R1; IF CC JUMP lab129 (BP);
lab129:
  CC = R0 < R1; IF CC JUMP lab130 (BP);
lab130:
  CC = R0 < R1; IF CC JUMP lab131 (BP);
lab131:
  CC = R0 < R1; IF CC JUMP lab132 (BP);
lab132:
  CC = R0 < R1; IF CC JUMP lab133 (BP);
lab133:
  CC = R0 < R1; IF CC JUMP lab134 (BP);
lab134:
  CC = R0 < R1; IF CC JUMP lab135 (BP);
lab135:
  CC = R0 < R1; IF CC JUMP lab136 (BP);
lab136:
  CC = R0 < R1; IF CC JUMP lab137 (BP);
lab137:
  CC = R0 < R1; IF CC JUMP lab138 (BP);
lab138:
  CC = R0 < R1; IF CC JUMP lab139 (BP);
lab139:
  CC = R0 < R1; IF CC JUMP lab140 (BP);
lab140:
  CC = R0 < R1; IF CC JUMP lab141 (BP);
lab141:
  CC = R0 < R1; IF CC JUMP lab142 (BP);
lab142:
  CC = R0 < R1; IF CC JUMP lab143 (BP);
lab143:
  CC = R0 < R1; IF CC JUMP lab144 (BP);
lab144:
  CC = R0 < R1; IF CC JUMP lab145 (BP);
lab145:
  CC = R0 < R1; IF CC JUMP lab146 (BP);
lab146:
  CC = R0 < R1; IF CC JUMP lab147 (BP);
lab147:
  CC = R0 < R1; IF CC JUMP lab148 (BP);
lab148:
  CC = R0 < R1; IF CC JUMP lab149 (BP);
lab149:
  CC = R0 < R1; IF CC JUMP lab150 (BP);
lab150:
  R6 = CYCLES;
  R3 = R6 - R7;
  R0 = R3;
  DBG R0;
  R0 = 3; R1 = 5;
  R6 = CYCLES;
  R7 = R6;
  JUMP.S lab151;
lab151:
  JUMP.S lab152;
lab152:
  JUMP.S lab153;
lab153:
  JUMP.S lab154;
lab154:
  JUMP.S lab155;
lab155:
  JUMP.S lab156;
lab156:
  JUMP.S lab157;
lab157:
  JUMP.S lab158;
lab158:
  JUMP.S lab159;
lab159:
  JUMP.S lab160;
lab160:
  JUMP.S lab161;
lab161:
  JUMP.S lab162;
lab162:
  JUMP.S lab163;
lab163:
  JUMP.S lab164;
lab164:
  JUMP.S lab165;
lab165:
  JUMP.S lab166;
lab166:
  JUMP.S lab167;
lab167:
  JUMP.S lab168;
lab168:
  JUMP.S lab169;
lab169:
  JUMP.S lab170;
lab170:
  JUMP.S lab171;
lab171:
  JUMP.S lab172;
lab172:
  JUMP.S lab173;
lab173:
  JUMP.S lab174;
lab174:
  JUMP.S lab175;
lab175:
  JUMP.S lab176;
lab176:
  JUMP.S lab177;
lab177:
  JUMP.S lab178;
lab178:
  JUMP.S lab179;
lab179:
  JUMP.S lab180;
lab180:
  JUMP.S lab181;
lab181:
  JUMP.S lab182;
lab182:
  JUMP.S lab183;
lab183:
  JUMP.S lab184;
lab184:
  JUMP.S lab185;
lab185:
  JUMP.S lab186;
lab186:
  JUMP.S lab187;
lab187:
  JUMP.S lab188;
lab188:
  JUMP.S lab189;
lab189:
  JUMP.S lab190;
lab190:
  JUMP.S lab191;
lab191:
  JUMP.S lab192;
lab192:
  JUMP.S lab193;
lab193:
  JUMP.S lab194;
lab194:
  JUMP.S lab195;
lab195:
  JUMP.S lab196;
lab196:
  JUMP.S lab197;
lab197:
  JUMP.S lab198;
lab198:
  JUMP.S lab199;
lab199:
  JUMP.S lab200;
lab200:
  R6 = CYCLES;
  R3 = R6 - R7;
  R0 = R3;
  DBG R0;
  R0 = 3; R1 = 5;
  R6 = CYCLES;
  R7 = R6;
  CC = R0 < R1; IF CC R2 = R3;
  CC = R0 < R1; IF CC R2 = R3;
  CC = R0 < R1; IF CC R2 = R3;
  CC = R0 < R1; IF CC R2 = R3;
  CC = R0 < R1; IF CC R2 = R3;
  CC = R0 < R1; IF CC R2 = R3;
  CC = R0 < R1; IF CC R2 = R3;
  CC = R0 < R1; IF CC R2 = R3;
  CC = R0 < R1; IF CC R2 = R3;
  CC = R0 < R1; IF CC R2 = R3;
  CC = R0 < R1; IF CC R2 = R3;
  CC = R0 < R1; IF CC R2 = R3;
  CC = R0 < R1; IF CC R2 = R3;
  CC = R0 < R1; IF CC R2 = R3;
  CC = R0 < R1; IF CC R2 = R3;
  CC = R0 < R1; IF CC R2 = R3;
  CC = R0 < R1; IF CC R2 = R3;
  CC = R0 < R1; IF CC R2 = R3;
  CC = R0 < R1; IF CC R2 = R3;
  CC = R0 < R1; IF CC R2 = R3;
  CC = R0 < R1; IF CC R2 = R3;
  CC = R0 < R1; IF CC R2 = R3;
  CC = R0 < R1; IF CC R2 = R3;
  CC = R0 < R1; IF CC R2 = R3;
  CC = R0 < R1; IF CC R2 = R3;
  CC = R0 < R1; IF CC R2 = R3;
  CC = R0 < R1; IF CC R2 = R3;
  CC = R0 < R1; IF CC R2 = R3;
  CC = R0 < R1; IF CC R2 = R3;
  CC = R0 < R1; IF CC R2 = R3;
  CC = R0 < R1; IF CC R2 = R3;
  CC = R0 < R1; IF CC R2 = R3;
  CC = R0 < R1; IF CC R2 = R3;
  CC = R0 < R1; IF CC R2 = R3;
  CC = R0 < R1; IF CC R2 = R3;
  CC = R0 < R1; IF CC R2 = R3;
  CC = R0 < R1; IF CC R2 = R3;
  CC = R0 < R1; IF CC R2 = R3;
  CC = R0 < R1; IF CC R2 = R3;
  CC = R0 < R1; IF CC R2 = R3;
  CC = R0 < R1; IF CC R2 = R3;
  CC = R0 < R1; IF CC R2 = R3;
  CC = R0 < R1; IF CC R2 = R3;
  CC = R0 < R1; IF CC R2 = R3;
  CC = R0 < R1; IF CC R2 = R3;
  CC = R0 < R1; IF CC R2 = R3;
  CC = R0 < R1; IF CC R2 = R3;
  CC = R0 < R1; IF CC R2 = R3;
  CC = R0 < R1; IF CC R2 = R3;
  CC = R0 < R1; IF CC R2 = R3;
  R6 = CYCLES;
  R3 = R6 - R7;
  R0 = R3;
  DBG R0;
  R0 = 3; R1 = 5;
  R6 = CYCLES;
  R7 = R6;
  CC = R0 < R1;
  CC = R0 < R1;
  CC = R0 < R1;
  CC = R0 < R1;
  CC = R0 < R1;
  CC = R0 < R1;
  CC = R0 < R1;
  CC = R0 < R1;
  CC = R0 < R1;
  CC = R0 < R1;
  CC = R0 < R1;
  CC = R0 < R1;
  CC = R0 < R1;
  CC = R0 < R1;
  CC = R0 < R1;
  CC = R0 < R1;
  CC = R0 < R1;
  CC = R0 < R1;
  CC = R0 < R1;
  CC = R0 < R1;
  CC = R0 < R1;
  CC = R0 < R1;
  CC = R0 < R1;
  CC = R0 < R1;
  CC = R0 < R1;
  CC = R0 < R1;
  CC = R0 < R1;
  CC = R0 < R1;
  CC = R0 < R1;
  CC = R0 < R1;
  CC = R0 < R1;
  CC = R0 < R1;
  CC = R0 < R1;
  CC = R0 < R1;
  CC = R0 < R1;
  CC = R0 < R1;
  CC = R0 < R1;
  CC = R0 < R1;
  CC = R0 < R1;
  CC = R0 < R1;
  CC = R0 < R1;
  CC = R0 < R1;
  CC = R0 < R1;
  CC = R0 < R1;
  CC = R0 < R1;
  CC = R0 < R1;
  CC = R0 < R1;
  CC = R0 < R1;
  CC = R0 < R1;
  CC = R0 < R1;
  R6 = CYCLES;
  R3 = R6 - R7;
  R0 = R3;
  DBG R0;
  R0 = 3; R1 = 5;
  R6 = CYCLES;
  R7 = R6;
  R0 = R1 + R2 (NS) || R3 = [P0 + 4] || NOP;
  R0 = R1 + R2 (NS) || R3 = [P0 + 4] || NOP;
  R0 = R1 + R2 (NS) || R3 = [P0 + 4] || NOP;
  R0 = R1 + R2 (NS) || R3 = [P0 + 4] || NOP;
  R0 = R1 + R2 (NS) || R3 = [P0 + 4] || NOP;
  R0 = R1 + R2 (NS) || R3 = [P0 + 4] || NOP;
  R0 = R1 + R2 (NS) || R3 = [P0 + 4] || NOP;
  R0 = R1 + R2 (NS) || R3 = [P0 + 4] || NOP;
  R0 = R1 + R2 (NS) || R3 = [P0 + 4] || NOP;
  R0 = R1 + R2 (NS) || R3 = [P0 + 4] || NOP;
  R0 = R1 + R2 (NS) || R3 = [P0 + 4] || NOP;
  R0 = R1 + R2 (NS) || R3 = [P0 + 4] || NOP;
  R0 = R1 + R2 (NS) || R3 = [P0 + 4] || NOP;
  R0 = R1 + R2 (NS) || R3 = [P0 + 4] || NOP;
  R0 = R1 + R2 (NS) || R3 = [P0 + 4] || NOP;
  R0 = R1 + R2 (NS) || R3 = [P0 + 4] || NOP;
  R0 = R1 + R2 (NS) || R3 = [P0 + 4] || NOP;
  R0 = R1 + R2 (NS) || R3 = [P0 + 4] || NOP;
  R0 = R1 + R2 (NS) || R3 = [P0 + 4] || NOP;
  R0 = R1 + R2 (NS) || R3 = [P0 + 4] || NOP;
  R0 = R1 + R2 (NS) || R3 = [P0 + 4] || NOP;
  R0 = R1 + R2 (NS) || R3 = [P0 + 4] || NOP;
  R0 = R1 + R2 (NS) || R3 = [P0 + 4] || NOP;
  R0 = R1 + R2 (NS) || R3 = [P0 + 4] || NOP;
  R0 = R1 + R2 (NS) || R3 = [P0 + 4] || NOP;
  R0 = R1 + R2 (NS) || R3 = [P0 + 4] || NOP;
  R0 = R1 + R2 (NS) || R3 = [P0 + 4] || NOP;
  R0 = R1 + R2 (NS) || R3 = [P0 + 4] || NOP;
  R0 = R1 + R2 (NS) || R3 = [P0 + 4] || NOP;
  R0 = R1 + R2 (NS) || R3 = [P0 + 4] || NOP;
  R0 = R1 + R2 (NS) || R3 = [P0 + 4] || NOP;
  R0 = R1 + R2 (NS) || R3 = [P0 + 4] || NOP;
  R0 = R1 + R2 (NS) || R3 = [P0 + 4] || NOP;
  R0 = R1 + R2 (NS) || R3 = [P0 + 4] || NOP;
  R0 = R1 + R2 (NS) || R3 = [P0 + 4] || NOP;
  R0 = R1 + R2 (NS) || R3 = [P0 + 4] || NOP;
  R0 = R1 + R2 (NS) || R3 = [P0 + 4] || NOP;
  R0 = R1 + R2 (NS) || R3 = [P0 + 4] || NOP;
  R0 = R1 + R2 (NS) || R3 = [P0 + 4] || NOP;
  R0 = R1 + R2 (NS) || R3 = [P0 + 4] || NOP;
  R0 = R1 + R2 (NS) || R3 = [P0 + 4] || NOP;
  R0 = R1 + R2 (NS) || R3 = [P0 + 4] || NOP;
  R0 = R1 + R2 (NS) || R3 = [P0 + 4] || NOP;
  R0 = R1 + R2 (NS) || R3 = [P0 + 4] || NOP;
  R0 = R1 + R2 (NS) || R3 = [P0 + 4] || NOP;
  R0 = R1 + R2 (NS) || R3 = [P0 + 4] || NOP;
  R0 = R1 + R2 (NS) || R3 = [P0 + 4] || NOP;
  R0 = R1 + R2 (NS) || R3 = [P0 + 4] || NOP;
  R0 = R1 + R2 (NS) || R3 = [P0 + 4] || NOP;
  R0 = R1 + R2 (NS) || R3 = [P0 + 4] || NOP;
  R6 = CYCLES;
  R3 = R6 - R7;
  R0 = R3;
  DBG R0;
  R0 = 3; R1 = 5;
  R6 = CYCLES;
  R7 = R6;
  R0 = R1 + R2 (NS) || [P0 + 4] = R3 || NOP;
  R0 = R1 + R2 (NS) || [P0 + 4] = R3 || NOP;
  R0 = R1 + R2 (NS) || [P0 + 4] = R3 || NOP;
  R0 = R1 + R2 (NS) || [P0 + 4] = R3 || NOP;
  R0 = R1 + R2 (NS) || [P0 + 4] = R3 || NOP;
  R0 = R1 + R2 (NS) || [P0 + 4] = R3 || NOP;
  R0 = R1 + R2 (NS) || [P0 + 4] = R3 || NOP;
  R0 = R1 + R2 (NS) || [P0 + 4] = R3 || NOP;
  R0 = R1 + R2 (NS) || [P0 + 4] = R3 || NOP;
  R0 = R1 + R2 (NS) || [P0 + 4] = R3 || NOP;
  R0 = R1 + R2 (NS) || [P0 + 4] = R3 || NOP;
  R0 = R1 + R2 (NS) || [P0 + 4] = R3 || NOP;
  R0 = R1 + R2 (NS) || [P0 + 4] = R3 || NOP;
  R0 = R1 + R2 (NS) || [P0 + 4] = R3 || NOP;
  R0 = R1 + R2 (NS) || [P0 + 4] = R3 || NOP;
  R0 = R1 + R2 (NS) || [P0 + 4] = R3 || NOP;
  R0 = R1 + R2 (NS) || [P0 + 4] = R3 || NOP;
  R0 = R1 + R2 (NS) || [P0 + 4] = R3 || NOP;
  R0 = R1 + R2 (NS) || [P0 + 4] = R3 || NOP;
  R0 = R1 + R2 (NS) || [P0 + 4] = R3 || NOP;
  R0 = R1 + R2 (NS) || [P0 + 4] = R3 || NOP;
  R0 = R1 + R2 (NS) || [P0 + 4] = R3 || NOP;
  R0 = R1 + R2 (NS) || [P0 + 4] = R3 || NOP;
  R0 = R1 + R2 (NS) || [P0 + 4] = R3 || NOP;
  R0 = R1 + R2 (NS) || [P0 + 4] = R3 || NOP;
  R0 = R1 + R2 (NS) || [P0 + 4] = R3 || NOP;
  R0 = R1 + R2 (NS) || [P0 + 4] = R3 || NOP;
  R0 = R1 + R2 (NS) || [P0 + 4] = R3 || NOP;
  R0 = R1 + R2 (NS) || [P0 + 4] = R3 || NOP;
  R0 = R1 + R2 (NS) || [P0 + 4] = R3 || NOP;
  R0 = R1 + R2 (NS) || [P0 + 4] = R3 || NOP;
  R0 = R1 + R2 (NS) || [P0 + 4] = R3 || NOP;
  R0 = R1 + R2 (NS) || [P0 + 4] = R3 || NOP;
  R0 = R1 + R2 (NS) || [P0 + 4] = R3 || NOP;
  R0 = R1 + R2 (NS) || [P0 + 4] = R3 || NOP;
  R0 = R1 + R2 (NS) || [P0 + 4] = R3 || NOP;
  R0 = R1 + R2 (NS) || [P0 + 4] = R3 || NOP;
  R0 = R1 + R2 (NS) || [P0 + 4] = R3 || NOP;
  R0 = R1 + R2 (NS) || [P0 + 4] = R3 || NOP;
  R0 = R1 + R2 (NS) || [P0 + 4] = R3 || NOP;
  R0 = R1 + R2 (NS) || [P0 + 4] = R3 || NOP;
  R0 = R1 + R2 (NS) || [P0 + 4] = R3 || NOP;
  R0 = R1 + R2 (NS) || [P0 + 4] = R3 || NOP;
  R0 = R1 + R2 (NS) || [P0 + 4] = R3 || NOP;
  R0 = R1 + R2 (NS) || [P0 + 4] = R3 || NOP;
  R0 = R1 + R2 (NS) || [P0 + 4] = R3 || NOP;
  R0 = R1 + R2 (NS) || [P0 + 4] = R3 || NOP;
  R0 = R1 + R2 (NS) || [P0 + 4] = R3 || NOP;
  R0 = R1 + R2 (NS) || [P0 + 4] = R3 || NOP;
  R0 = R1 + R2 (NS) || [P0 + 4] = R3 || NOP;
  R6 = CYCLES;
  R3 = R6 - R7;
  R0 = R3;
  DBG R0;
  R0 = 3; R1 = 5;
  R6 = CYCLES;
  R7 = R6;
  R0 = R1 + R2 (NS) || [P0] = R3 || R4 = [I0];
  R0 = R1 + R2 (NS) || [P0] = R3 || R4 = [I0];
  R0 = R1 + R2 (NS) || [P0] = R3 || R4 = [I0];
  R0 = R1 + R2 (NS) || [P0] = R3 || R4 = [I0];
  R0 = R1 + R2 (NS) || [P0] = R3 || R4 = [I0];
  R0 = R1 + R2 (NS) || [P0] = R3 || R4 = [I0];
  R0 = R1 + R2 (NS) || [P0] = R3 || R4 = [I0];
  R0 = R1 + R2 (NS) || [P0] = R3 || R4 = [I0];
  R0 = R1 + R2 (NS) || [P0] = R3 || R4 = [I0];
  R0 = R1 + R2 (NS) || [P0] = R3 || R4 = [I0];
  R0 = R1 + R2 (NS) || [P0] = R3 || R4 = [I0];
  R0 = R1 + R2 (NS) || [P0] = R3 || R4 = [I0];
  R0 = R1 + R2 (NS) || [P0] = R3 || R4 = [I0];
  R0 = R1 + R2 (NS) || [P0] = R3 || R4 = [I0];
  R0 = R1 + R2 (NS) || [P0] = R3 || R4 = [I0];
  R0 = R1 + R2 (NS) || [P0] = R3 || R4 = [I0];
  R0 = R1 + R2 (NS) || [P0] = R3 || R4 = [I0];
  R0 = R1 + R2 (NS) || [P0] = R3 || R4 = [I0];
  R0 = R1 + R2 (NS) || [P0] = R3 || R4 = [I0];
  R0 = R1 + R2 (NS) || [P0] = R3 || R4 = [I0];
  R0 = R1 + R2 (NS) || [P0] = R3 || R4 = [I0];
  R0 = R1 + R2 (NS) || [P0] = R3 || R4 = [I0];
  R0 = R1 + R2 (NS) || [P0] = R3 || R4 = [I0];
  R0 = R1 + R2 (NS) || [P0] = R3 || R4 = [I0];
  R0 = R1 + R2 (NS) || [P0] = R3 || R4 = [I0];
  R0 = R1 + R2 (NS) || [P0] = R3 || R4 = [I0];
  R0 = R1 + R2 (NS) || [P0] = R3 || R4 = [I0];
  R0 = R1 + R2 (NS) || [P0] = R3 || R4 = [I0];
  R0 = R1 + R2 (NS) || [P0] = R3 || R4 = [I0];
  R0 = R1 + R2 (NS) || [P0] = R3 || R4 = [I0];
  R0 = R1 + R2 (NS) || [P0] = R3 || R4 = [I0];
  R0 = R1 + R2 (NS) || [P0] = R3 || R4 = [I0];
  R0 = R1 + R2 (NS) || [P0] = R3 || R4 = [I0];
  R0 = R1 + R2 (NS) || [P0] = R3 || R4 = [I0];
  R0 = R1 + R2 (NS) || [P0] = R3 || R4 = [I0];
  R0 = R1 + R2 (NS) || [P0] = R3 || R4 = [I0];
  R0 = R1 + R2 (NS) || [P0] = R3 || R4 = [I0];
  R0 = R1 + R2 (NS) || [P0] = R3 || R4 = [I0];
  R0 = R1 + R2 (NS) || [P0] = R3 || R4 = [I0];
  R0 = R1 + R2 (NS) || [P0] = R3 || R4 = [I0];
  R0 = R1 + R2 (NS) || [P0] = R3 || R4 = [I0];
  R0 = R1 + R2 (NS) || [P0] = R3 || R4 = [I0];
  R0 = R1 + R2 (NS) || [P0] = R3 || R4 = [I0];
  R0 = R1 + R2 (NS) || [P0] = R3 || R4 = [I0];
  R0 = R1 + R2 (NS) || [P0] = R3 || R4 = [I0];
  R0 = R1 + R2 (NS) || [P0] = R3 || R4 = [I0];
  R0 = R1 + R2 (NS) || [P0] = R3 || R4 = [I0];
  R0 = R1 + R2 (NS) || [P0] = R3 || R4 = [I0];
  R0 = R1 + R2 (NS) || [P0] = R3 || R4 = [I0];
  R0 = R1 + R2 (NS) || [P0] = R3 || R4 = [I0];
  R6 = CYCLES;
  R3 = R6 - R7;
  R0 = R3;
  DBG R0;
  R0 = 3; R1 = 5;
  R6 = CYCLES;
  R7 = R6;
  A1 = R1.L * R2.H, A0 = R1.L * R2.L (IS);
  A1 = R1.L * R2.H, A0 = R1.L * R2.L (IS);
  A1 = R1.L * R2.H, A0 = R1.L * R2.L (IS);
  A1 = R1.L * R2.H, A0 = R1.L * R2.L (IS);
  A1 = R1.L * R2.H, A0 = R1.L * R2.L (IS);
  A1 = R1.L * R2.H, A0 = R1.L * R2.L (IS);
  A1 = R1.L * R2.H, A0 = R1.L * R2.L (IS);
  A1 = R1.L * R2.H, A0 = R1.L * R2.L (IS);
  A1 = R1.L * R2.H, A0 = R1.L * R2.L (IS);
  A1 = R1.L * R2.H, A0 = R1.L * R2.L (IS);
  A1 = R1.L * R2.H, A0 = R1.L * R2.L (IS);
  A1 = R1.L * R2.H, A0 = R1.L * R2.L (IS);
  A1 = R1.L * R2.H, A0 = R1.L * R2.L (IS);
  A1 = R1.L * R2.H, A0 = R1.L * R2.L (IS);
  A1 = R1.L * R2.H, A0 = R1.L * R2.L (IS);
  A1 = R1.L * R2.H, A0 = R1.L * R2.L (IS);
  A1 = R1.L * R2.H, A0 = R1.L * R2.L (IS);
  A1 = R1.L * R2.H, A0 = R1.L * R2.L (IS);
  A1 = R1.L * R2.H, A0 = R1.L * R2.L (IS);
  A1 = R1.L * R2.H, A0 = R1.L * R2.L (IS);
  A1 = R1.L * R2.H, A0 = R1.L * R2.L (IS);
  A1 = R1.L * R2.H, A0 = R1.L * R2.L (IS);
  A1 = R1.L * R2.H, A0 = R1.L * R2.L (IS);
  A1 = R1.L * R2.H, A0 = R1.L * R2.L (IS);
  A1 = R1.L * R2.H, A0 = R1.L * R2.L (IS);
  A1 = R1.L * R2.H, A0 = R1.L * R2.L (IS);
  A1 = R1.L * R2.H, A0 = R1.L * R2.L (IS);
  A1 = R1.L * R2.H, A0 = R1.L * R2.L (IS);
  A1 = R1.L * R2.H, A0 = R1.L * R2.L (IS);
  A1 = R1.L * R2.H, A0 = R1.L * R2.L (IS);
  A1 = R1.L * R2.H, A0 = R1.L * R2.L (IS);
  A1 = R1.L * R2.H, A0 = R1.L * R2.L (IS);
  A1 = R1.L * R2.H, A0 = R1.L * R2.L (IS);
  A1 = R1.L * R2.H, A0 = R1.L * R2.L (IS);
  A1 = R1.L * R2.H, A0 = R1.L * R2.L (IS);
  A1 = R1.L * R2.H, A0 = R1.L * R2.L (IS);
  A1 = R1.L * R2.H, A0 = R1.L * R2.L (IS);
  A1 = R1.L * R2.H, A0 = R1.L * R2.L (IS);
  A1 = R1.L * R2.H, A0 = R1.L * R2.L (IS);
  A1 = R1.L * R2.H, A0 = R1.L * R2.L (IS);
  A1 = R1.L * R2.H, A0 = R1.L * R2.L (IS);
  A1 = R1.L * R2.H, A0 = R1.L * R2.L (IS);
  A1 = R1.L * R2.H, A0 = R1.L * R2.L (IS);
  A1 = R1.L * R2.H, A0 = R1.L * R2.L (IS);
  A1 = R1.L * R2.H, A0 = R1.L * R2.L (IS);
  A1 = R1.L * R2.H, A0 = R1.L * R2.L (IS);
  A1 = R1.L * R2.H, A0 = R1.L * R2.L (IS);
  A1 = R1.L * R2.H, A0 = R1.L * R2.L (IS);
  A1 = R1.L * R2.H, A0 = R1.L * R2.L (IS);
  A1 = R1.L * R2.H, A0 = R1.L * R2.L (IS);
  R6 = CYCLES;
  R3 = R6 - R7;
  R0 = R3;
  DBG R0;
  R0 = 3; R1 = 5;
  P0 = 1; R0 = 0; EXCPT 0;
1: jump 1b;
