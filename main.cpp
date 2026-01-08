// src/main.cpp - by RustyHoodie323 a.k.a. KhanMarauder

#include <fstream>
#include <iostream>
#include <string>
#include <sstream>
#include <vector>
#include "helper.cpp"




enum class TokenT {
	// Definitions
	func_def, // -> fn <- x() {} | -> fn <- x!() {}
	var_def,  // -> let <- x;
	enum_def, // -> enum <- x {};
	obj_def,  // -> datagroup <- x {}; | -> class <- x {};

	// Operations
	op_add, // +
	op_sub, // -
	op_mul, // *
	op_div, // /
	op_asn, // =
	op_inc, // ++
	op_dec, // --
	op_inn, // +=
	op_dcn, // -=
	op_lbs, // <<
	op_rbs, // >>

	// Comparisons
	comp_grtr,       // >
	comp_less,       // <
	comp_equl,       // ==
	comp_neql,       // !=
	comp_grtr_eq,    // >=
	comp_less_eq,    // <=
	comp_equl_strct, // ===
	comp_neql_strct, // !==

	// Identifiers
	identifier,

	// Literals
	lit_str, // String ("")
	lit_ust, // String without \0 at end (``)
	lit_int, // Integer (0123 or 123)
	lit_lng, // Long integer (12345678901234567890)
	lit_flt, // Float (123.0f)
	lit_dbl, // Double (123.0d)
	lit_hex, // Hexadecimal (0x123ABC or 0x123abc)
	lit_bin, // Binary (0b10101010)

	// Special characters
	char_oparen, // (
	char_cparen, // )
	char_oscope, // {
	char_cscope, // }
	char_ine,    // ;
	char_gscope, // !

	// Keywords
	keywd_ret, // return x;
	keywd_ext, // exit(x);

	// Error tokens
	eof // End of file
};

struct Token {
	TokenT type;
	std::string data;
	bool is_const;
	unsigned int line;
	unsigned int column;

	Token(TokenT type, std::string data, bool is_const, int line, int column) {
		this->type = type;
		this->data = data;
		this->is_const = is_const;
		this->line = (unsigned int)line;
		this->column = (unsigned int)column;
	}
};

std::string parse_file(const char* fname) {
	std::ifstream src_file(fname);
	std::vector<Token> tokens;

	if (!src_file.is_open()) {
		std::cerr << "\x1b[1mevrc: \x1b[31mfatal error:\x1b[0m unable to open input file." << std::endl;
		exit(-1);
	}

	char c;
	std::stringstream buf;
	int line_n = 1;
	int clmn_n = 0;

	auto flush_buffer = [&](bool treat_as_end = false) {
		std::string buf_s = buf.str();
		if (buf_s.empty()) { buf.str(""); buf.clear(); return; }

		if (buf_s == "return") tokens.emplace_back(TokenT::keywd_ret, "return", true, line_n, clmn_n);
		else if (buf_s == "exit") tokens.emplace_back(TokenT::keywd_ext, "exit", true, line_n, clmn_n);
		else if (buf_s == "fn") tokens.emplace_back(TokenT::func_def, "fn", true, line_n, clmn_n);
		else if (is_integer(buf_s)) tokens.emplace_back(TokenT::lit_int, buf_s, true, line_n, clmn_n);
		else if (is_decimal(buf_s.c_str())) tokens.emplace_back(TokenT::lit_flt, buf_s, true, line_n, clmn_n);
		else if (is_vident(buf_s)) tokens.emplace_back(TokenT::identifier, buf_s, false, line_n, clmn_n);

		buf.str(""); buf.clear();
	};

	auto push_single_char_token = [&](char ch) {
		switch (ch) {
			case '(': tokens.emplace_back(TokenT::char_oparen, "(", false, line_n, clmn_n); break;
			case ')': tokens.emplace_back(TokenT::char_cparen, ")", false, line_n, clmn_n); break;
			case '{': tokens.emplace_back(TokenT::char_oscope, "{", false, line_n, clmn_n); break;
			case '}': tokens.emplace_back(TokenT::char_cscope, "}", false, line_n, clmn_n); break;
			case ';': tokens.emplace_back(TokenT::char_ine, ";", false, line_n, clmn_n); break;
			case '!': tokens.emplace_back(TokenT::char_gscope, "!", false, line_n, clmn_n); break;
			default: break;
		}
	};

	// ===== LEXER =====
	while (src_file.get(c)) {
		if (c == '\n') { line_n++; clmn_n = 0; } else clmn_n++;

		// Skip comments
		if (c == '/' && src_file.peek() == '/') {
			src_file.get(c);
			while (src_file.get(c) && c != '\n') clmn_n++;
			line_n++; clmn_n = 0; flush_buffer(true); continue;
		}
		if (c == '/' && src_file.peek() == '*') {
			src_file.get(c);
			while (src_file.get(c)) {
				if (c == '\n') { line_n++; clmn_n = 0; continue; }
				if (c == '*' && src_file.peek() == '/') { src_file.get(c); clmn_n++; break; }
				clmn_n++;
			}
			flush_buffer(true); continue;
		}

		bool space_char = (c == ' ' || c == '\n' || c == '\t' || c == '\r');
		bool is_delim = space_char || c == '(' || c == ')' || c == '{' || c == '}' || c == ';' ||
			c == '+' || c == '-' || c == '*' || c == '<' || c == '>' || c == '=' || c == '!' || c == '/';

		if (is_delim) {
			flush_buffer(true);
			if (space_char) continue;

			// Operators and multi-char handling
			if (c == '+') {
				if (src_file.peek() == '+') { src_file.get(c); clmn_n++; tokens.emplace_back(TokenT::op_inc, "++", false, line_n, clmn_n); }
				else if (src_file.peek() == '=') { src_file.get(c); clmn_n++; tokens.emplace_back(TokenT::op_inn, "+=", false, line_n, clmn_n); }
				else tokens.emplace_back(TokenT::op_add, "+", false, line_n, clmn_n);
				continue;
			} else if (c == '-') {
				if (src_file.peek() == '-') { src_file.get(c); clmn_n++; tokens.emplace_back(TokenT::op_dec, "--", false, line_n, clmn_n); }
				else if (src_file.peek() == '=') { src_file.get(c); clmn_n++; tokens.emplace_back(TokenT::op_dcn, "-=", false, line_n, clmn_n); }
				else tokens.emplace_back(TokenT::op_sub, "-", false, line_n, clmn_n);
				continue;
			} else if (c == '*') { tokens.emplace_back(TokenT::op_mul, "*", false, line_n, clmn_n); continue; }
			else if (c == '/') { tokens.emplace_back(TokenT::op_div, "/", false, line_n, clmn_n); continue; }
			else if (c == '<') { tokens.emplace_back(TokenT::comp_less, "<", false, line_n, clmn_n); continue; }
			else if (c == '>') { tokens.emplace_back(TokenT::comp_grtr, ">", false, line_n, clmn_n); continue; }
			else if (c == '=') { tokens.emplace_back(TokenT::op_asn, "=", false, line_n, clmn_n); continue; }
			else if (c == '!') tokens.emplace_back(TokenT::char_gscope, "!", false, line_n, clmn_n);
			else push_single_char_token(c);
			continue;
		} else { buf << c; }
	}

	flush_buffer(true);
	tokens.emplace_back(TokenT::eof, "", false, line_n, clmn_n);

	// ===== PARSE TREE =====
	std::stringstream assembly_output;
	unsigned int indent_size = 0;
	std::vector<std::string> global_functions;
	std::vector<std::string> global_assn_vars;
	std::vector<std::string> global_uassn_vars;

	for (int i = 0; i < (int)tokens.size(); i++) {
		Token& tt = tokens.at(i);
		TokenT ttt = tt.type;
		Token nt = (i + 1 < (int)tokens.size()) ? tokens.at(i + 1) : Token(TokenT::eof, "", false, 0, 0);
		TokenT ntt = nt.type;

		// Function
		if (ttt == TokenT::func_def && ntt == TokenT::identifier) {
			bool is_global = false;
			if (i + 2 < (int)tokens.size() && tokens.at(i + 2).type == TokenT::char_gscope) is_global = true;
			if (is_global) global_functions.push_back(nt.data);

			std::string indent_v(indent_size, '\t');
			assembly_output << indent_v << nt.data << ":\n";

			// Move i to opening scope
			int paren_count = 0;
			for (int j = i + 2; j < (int)tokens.size(); j++) {
				if (tokens.at(j).type == TokenT::char_oscope && paren_count <= 0) { i = j; break; }
				else if (tokens.at(j).type == TokenT::char_oparen) paren_count++;
				else if (tokens.at(j).type == TokenT::char_cparen) paren_count--;
			}
			indent_size++;
			continue;
		}

		// Variable declaration
		else if (ttt == TokenT::var_def && ntt == TokenT::identifier) {
			std::string var_name = nt.data;
			bool is_global = false;
			int lookahead = i + 2;

			while (lookahead < (int)tokens.size()) {
				TokenT la_type = tokens[lookahead].type;
				if (la_type == TokenT::char_gscope) is_global = true;
				if (la_type == TokenT::op_asn || la_type == TokenT::char_ine) break;
				lookahead++;
			}

			TokenT next_type = (lookahead < (int)tokens.size()) ? tokens[lookahead].type : TokenT::eof;

			if (next_type == TokenT::op_asn) { // Assigned
				Token& value_tok = tokens.at(lookahead + 1);
				Token& sem_tok = tokens.at(lookahead + 2);

				if (is_global) global_assn_vars.push_back(var_name + " = " + value_tok.data);
				else {
					std::string indent_v(indent_size, '\t');
					assembly_output << indent_v << "mov " << var_name << ", " << value_tok.data << "\n";
				}

				i = lookahead + 2;
				continue;
			}
			else if (next_type == TokenT::char_ine) { // Unassigned
				if (is_global) global_uassn_vars.push_back(var_name);
				else {
					std::string indent_v(indent_size, '\t');
					assembly_output << indent_v << "mov " << var_name << ", 0\n";
				}
				i = lookahead;
				continue;
			}
			else {
				std::cerr << fname << ": error in line " << nt.line
					<< ": expected '=' or ';' after variable declaration." << std::endl;
			}
		}

		else if (ttt == TokenT::char_oscope) { indent_size++; continue; }
		else if (ttt == TokenT::char_cscope) { if (indent_size > 0) indent_size--; continue; }

		// Return
		else if (ttt == TokenT::keywd_ret) {
			std::string indent_v(indent_size, '\t');
			if (ntt == TokenT::lit_int || ntt == TokenT::identifier) {
				assembly_output << indent_v << "mov rax, " << nt.data << "\n" << indent_v << "ret\n";
				i += 2; continue;
			}
		}

		// Exit
		else if (ttt == TokenT::keywd_ext) {
			std::string indent_v(indent_size, '\t');
			if (ntt == TokenT::char_oparen) {
				Token& arg_tok = tokens.at(i + 2);
				assembly_output << indent_v << "mov rax, 60\n" << indent_v << "mov rdi, " << arg_tok.data << "\n" << indent_v << "syscall\n";
				i += 3; continue;
			}
		}
	}

	// ===== GLOBAL VARIABLES =====
	// Unassigned
	assembly_output << "section .bss\n";
	for (const auto& v : global_uassn_vars) assembly_output << "\t" << v << ": resd 1\n";

	// Assigned
	assembly_output << "section .data\n";
	for (const auto& v : global_assn_vars) {
		auto pos = v.find('=');
		std::string name = v.substr(0, pos - 1);
		std::string val = v.substr(pos + 2);
		assembly_output << "\t" << name << ": dd " << val << "\n";
	}

	// Global functions
	assembly_output << "section .text\n";
	for (const auto& f : global_functions) assembly_output << "\tglobal " << f << "\n";

	return assembly_output.str();
}




int main(int argc, char* argv[]) {
	if (argc < 2) {
		std::cerr << "\x1b[1mevrc: \x1b[31mfatal error:\x1b[0m no input files." << std::endl;
		std::cerr << "compilation terminated." << std::endl;
		return -1;
	}

	// Create the required directories
	system("mkdir -p target/src"); // Make the create src directory
	system("mkdir -p target/obj"); // Make the create object directory
	system("mkdir -p target/build"); // Make the create build directory


	try {
		// Parse each file in the arguments
		for (int i = 1; i < argc; i++) {
		if (std::string(argv[i]).find("-") == 0) continue; // If the argument is starts with "-", then continue

		std::string assembly_src = parse_file(argv[i]);
		std::string fname = std::string("target/src/asm") + std::to_string(i) + std::string(".asm");
		std::ofstream assembly_out(fname);
		if (!assembly_out.is_open()) {
		std::cerr << "\x1b[1mevrc: \x1b[31mfatal error:\x1b[0m unable to write to disk." << std::endl;
		std::cerr << "compilation terminated." << std::endl;
		return -1;
		}

		// DEBUG: print the assembly src
		std::cout << assembly_src;

		assembly_out << assembly_src; // Write the assembly source
		assembly_out.close(); // Close the file

		// Build the assembly files
		system((
		std::string("nasm -felf64 ") + fname +
		std::string(" -o target/obj/asm") + std::to_string(i) + std::string(".o") // Specify the output as target/obj/asm + i + .o
		).c_str());
		}

		// Build the program
		system("ld target/obj/*.o -o target/build/evre.elf");

		return 0; // Success
	} catch (std::exception &e) {
		std::cerr << "\x1b[1mevrc: \x1b[31mfatal error:\x1b[0m internal error: " << e.what() << "." << std::endl;
		std::cerr << "compilation terminated." << std::endl;
		return -1; // Error
	}
}
