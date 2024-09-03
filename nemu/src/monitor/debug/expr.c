#include "nemu.h"

/* We use the POSIX regex functions to process regular expressions.
 * Type 'man regex' for more information about POSIX regex functions.
 */
#include <sys/types.h>
#include <regex.h>
#include <stdlib.h>

enum {
	NOTYPE = 256, EQ = 4,
	Num = 1, Resgister = 2,
	Hex = 3, NotEQ = 5,
	Or = 6, And = 7,
	Zuo = 8, You = 9,
	Leq = 10,
	Point , Neg
	
	/* TODO: Add more token types  */

};

static struct rule {
	char *regex;
	int token_type;
} rules[] = {

	/* TODO: Add more rules.
	 * Pay attention to the precedence level of different rules.
	 */

	{" +",	NOTYPE},				// spaces

	{"\\+", '+'},					// plus
	{"\\-", '-'},
	{"\\*", '*'},
	{"\\/", '/'},

	{"\\(", Zuo},
    {"\\)", You},
	{"<=", Leq}, 
	{"==", EQ},                      // equal
	{"!=",NotEQ},

	{"\\$[a-z]+", Resgister},
	{"0[xX][0-9a-fA-F]+", Hex},
	{"[0-9]+", Num},

	{"\\|\\|", Or},
	{"&&", And},
	{"!", '!'},	


};

#define NR_REGEX (sizeof(rules) / sizeof(rules[0]) )

static regex_t re[NR_REGEX];

/* Rules are used for many times.
 * Therefore we compile them only once before any usage.
 */
void init_regex() {
	int i;
	char error_msg[128];
	int ret;

	for(i = 0; i < NR_REGEX; i ++) {
		ret = regcomp(&re[i], rules[i].regex, REG_EXTENDED);
		if(ret != 0) {
			regerror(ret, &re[i], error_msg, 128);
			Assert(ret == 0, "regex compilation failed: %s\n%s", error_msg, rules[i].regex);
		}
	}
}

typedef struct token {
	int type;
	char str[32];
} Token;

Token tokens[32];
int nr_token;

static bool make_token(char *e) {
	int position = 0;
	int i;
	regmatch_t pmatch;
	
	nr_token = 0;

	while(e[position] != '\0') {
		/* Try all rules one by one. */
		for(i = 0; i < NR_REGEX; i ++) {
			if(regexec(&re[i], e + position, 1, &pmatch, 0) == 0 && pmatch.rm_so == 0) {
				char *substr_start = e + position;
				int substr_len = pmatch.rm_eo;

				Log("match rules[%d] = \"%s\" at position %d with len %d: %.*s", i, rules[i].regex, position, substr_len, substr_len, substr_start);
				position += substr_len;

				/* TODO: Now a new token is recognized with rules[i]. Add codes
				 * to record the token in the array `tokens'. For certain types
				 * of tokens, some extra actions should be performed.
				 Bad expression 
				 */
				Token tmp_token;
				switch(rules[i].token_type) {
					 case '+':
                        tmp_token.type = '+';
                        tokens[nr_token ++] = tmp_token;
                        break;
                    case '-':
                        tmp_token.type = '-';
                        tokens[nr_token ++] = tmp_token;
                        break;
                    case '*':
                        tmp_token.type = '*';
                        tokens[nr_token ++] = tmp_token;
                        break;
                    case '/':
                        tmp_token.type = '/';
                        tokens[nr_token ++] = tmp_token;
                        break;
                    case 256:
                        break;
                    case '!':
                        tmp_token.type = '!';
                        tokens[nr_token ++] = tmp_token;
                        break;
                    case 9:
                        tmp_token.type = ')';
                        tokens[nr_token ++] = tmp_token;
                        break;
                    case 8:
                        tmp_token.type = '(';
                        tokens[nr_token ++] = tmp_token;
                        break;
					 case 1: // num
                        tokens[nr_token].type = 1;
                        strncpy(tokens[nr_token].str, &e[position - substr_len], substr_len);
                        nr_token ++;
                        break;
                    case 2: // regex
                        tokens[nr_token].type = 2;
                        strncpy(tokens[nr_token].str, &e[position - substr_len], substr_len);
                        nr_token ++;
                        break;
                    case 3: // HEX
                        tokens[nr_token].type = 3;
                        strncpy(tokens[nr_token].str, &e[position - substr_len], substr_len);
                        nr_token ++;
                        break;
                    case 4:
                        tokens[nr_token].type = 4;
                        strcpy(tokens[nr_token].str, "==");
                        nr_token++;
                        break;
                    case 5:
                        tokens[nr_token].type = 5;
                        strcpy(tokens[nr_token].str, "!=");
                        nr_token++;case 6:
                        tokens[nr_token].type = 6;
                        strcpy(tokens[nr_token].str, "||");
                        nr_token++;
                        break;
                    case 7:
                        tokens[nr_token].type = 7;
                        strcpy(tokens[nr_token].str, "&&");
                        nr_token++;
                        break;
                    case 10:
                        tokens[nr_token].type = 10;
                        strcpy(tokens[nr_token].str, "<=");
                        nr_token ++;
                        break;

					default: panic("please implement me");
					break;
				}
				break;
			}
		}

		if(i == NR_REGEX) {
			printf("no match at position %d\n%s\n%*.s^\n", position, e, position, "");
			return false;
		}
	}

	return true; 
}

bool check_parentheses(int p, int q){
	int a;
	int j = 0, k = 0;
	if (tokens[p].type == '(' || tokens[q].type == ')'){
		for (a = p; a <= q; a++){
			if (tokens[a].type == '('){
				j++;
			}
			if (tokens[a].type == ')'){
				k++;
			}
			if (a != q && j == k){
				return false;
			}
		}
		if (j == k){
				return true;
			} else {
				return false;
			}
	}
	return false;
}

int dominant_operator(int p, int q){
	int step = 0;
	int i;
	int op = -1;
	int pri = 0;
    
	for (i = p; i <= q; i++){
		if (tokens[i].type == '('){
			step++;
		}
		if (tokens[i].type == ')'){
			step--;
		}
	
		if (step == 0){
		if (tokens[i].type == Or){
			if (pri < 51){
				op = i;
				pri = 51;
			}
		} else if (tokens[i].type == And){
			if (pri < 50){
				op = i;
				pri = 50;
			}
		} else if (tokens[i].type == EQ || tokens[i].type == NotEQ){
			if (pri < 49){
				op = i;
				pri = 49;
			}
		} else if (tokens[i].type == '+' || tokens[i].type == '-'){
			if (pri < 48){
				op = i;
				pri = 48;
			}
		} else if (tokens[i].type == '*' || tokens[i].type == '/'){
			if (pri < 46){
				op = i;
				pri = 46;
			}
		}
		else if (step < 0){
			return -2;
		}
	}
	}
	return op;
}

uint32_t eval(int p, int q){
	int result = 0;
	int op;
	int val1, val2;
	if (p > q){
		assert(0);
	} else if (p == q){
		if (tokens[p].type == Num){
			sscanf(tokens[p].str, "%d", &result);
			return result;
		} else if (tokens[p].type == Hex){
			int i = 2;
			while(tokens[p].str[i] != 0){
				result *= 16;
				result += tokens[p].str[i] < 58 ? tokens[p].str[i] - '0' : tokens[p].str[i] - 'a' + 10;
				i++;
			}
		} else if (tokens[p].type == Resgister){
			if (!strcmp(tokens[p].str, "$eax")){
					return cpu.eax;
				} else if (!strcmp(tokens[p].str, "$ecx")){
					return cpu.ecx;
				} else if (!strcmp(tokens[p].str, "$edx")){
					return cpu.edx;
				} else if (!strcmp(tokens[p].str, "$ebx")){
					return cpu.ebx;
				} else if (!strcmp(tokens[p].str, "$esp")){
					return cpu.esp;
				} else if (!strcmp(tokens[p].str, "$ebp")){
					return cpu.ebp;
				} else if (!strcmp(tokens[p].str, "$esi")){
					return cpu.esi;
				} else if (!strcmp(tokens[p].str, "$edi")){
					return cpu.edi;
				} else if (!strcmp(tokens[p].str, "$eip")){
					return cpu.eip;
				} else {
					return 0;
				}
		} else {
			assert(0);
			}
	 } else if (check_parentheses(p, q) == true){
	 	return eval(p + 1, q - 1);
	 } else {
		op = dominant_operator(p, q);
	 	if (op == -2){
			assert(0);
		} 
		else if (op == -1){
			if(tokens[p].type == Point){
				if (!strcmp(tokens[p + 2].str, "$eax")){
					result = swaddr_read(cpu.eax, 4);
					return result;
				} else if (!strcmp(tokens[p + 2].str, "$ecx")){
					result = swaddr_read(cpu.ecx, 4);
					return result;
				} else if (!strcmp(tokens[p + 2].str, "$edx")){
					result = swaddr_read(cpu.edx, 4);
					return result;
				} else if (!strcmp(tokens[p + 2].str, "$ebx")){
					result = swaddr_read(cpu.ebx, 4);
					return result;
				} else if (!strcmp(tokens[p + 2].str, "$esp")){
					result = swaddr_read(cpu.esp, 4);
					return result;
				} else if (!strcmp(tokens[p + 2].str, "$ebp")){
					result = swaddr_read(cpu.ebp, 4);
					return result;
				} else if (!strcmp(tokens[p + 2].str, "$esi")){
					result = swaddr_read(cpu.esi, 4);
					return result;
				} else if (!strcmp(tokens[p + 2].str, "$edi")){
					result = swaddr_read(cpu.edi, 4);
					return result;
				} else if (!strcmp(tokens[p + 2].str, "$eip")){
					result = swaddr_read(cpu.eip, 4);
					return result;
				}
			}
			else if (tokens[p].type == Neg){
				sscanf(tokens[q].str, "%d", &result);
				return -result;
			}
			else if (tokens[p].type == '!'){
				sscanf(tokens[q].str, "%d", &result);
				return !result;
			} 
			else if (tokens[p].type == Resgister) {
				if (!strcmp(tokens[p].str, "$eax")){
					result = cpu.eax;
					return result;
				} else if (!strcmp(tokens[p].str, "$ecx")){
					result = cpu.ecx;
					return result;
				} else if (!strcmp(tokens[p].str, "$edx")){
					result = cpu.edx;
					return result;
				} else if (!strcmp(tokens[p].str, "$ebx")){
					result = cpu.ebx;
					return result;
				} else if (!strcmp(tokens[p].str, "$esp")){
					result = cpu.esp;
					return result;
				} else if (!strcmp(tokens[p].str, "$ebp")){
					result = cpu.ebp;
					return result;
				} else if (!strcmp(tokens[p].str, "$esi")){
					result = cpu.esi;
					return result;
				} else if (!strcmp(tokens[p].str, "$edi")){
					result = cpu.edi;
					return result;
				} else if (!strcmp(tokens[p].str, "$eip")){
					result = cpu.eip;
					return result;
				} else {
					assert(0);
					return 0;
				}
			}
		}
		val1 = eval(p, op - 1);
		val2 = eval(op + 1, q);

		switch (tokens[op].type){
			case '+' : return val1 + val2;	
			case '-' : return val1 - val2;
			case '*' : return val1 * val2;
			case '/' : return val1 / val2;
			case Or : return val1 || val2;
			case And : return val1 && val2;
			case EQ : 
				   if (val1 == val2){
					return 1;
				   } else {
					return 0;
				   }
			case NotEQ :
				   if (val1 != val2){
					return 1;
				    } else {
					return 0;
				    }
			default : assert(0);
		}
	 }
	return 0;
}

uint32_t expr(char *e, bool *success) {
	if(!make_token(e)) {
		*success = false;
		return 0;
	}

	/* TODO: Insert codes to evaluate the expression. 

	*/
	int i;
	for (i = 0; i < nr_token; i++){
		if (tokens[i].type == '*' && (i == 0 || (tokens[i - 1].type != Num && tokens[i - 1].type != Hex && tokens[i - 1].type != ')'))){
			tokens[i].type = Point;
		}
		if (tokens[i].type == '-' && (i == 0 || (tokens[i - 1].type != Num && tokens[i - 1].type != Hex && tokens[i - 1].type != ')'))){
			tokens[i].type = Neg;
		}
	}
	return eval(0, nr_token - 1);
	//panic("please implement me");
	return 0;
}

