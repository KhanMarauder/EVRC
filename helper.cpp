#include <string>
#include <cctype>

// Is_decimal kept but tightened: use std::isdigit with unsigned char
bool is_decimal(const char* src_str) {
	std::string str = src_str;

	if (str.empty()) return false;

	bool hasDecimalPoint = false;
	size_t startIndex = 0;

	if (str[0] == '-' || str[0] == '+') {
		startIndex = 1;
		if (str.length() == 1) return false;
	}

	bool sawDigit = false;
	for (size_t i = startIndex; i < str.length(); ++i) {
		unsigned char ch = (unsigned char)str[i];
		if (std::isdigit(ch)) {
			sawDigit = true;
		} else if (str[i] == '.') {
			if (hasDecimalPoint) return false;
			hasDecimalPoint = true;
		} else {
			return false;
		}
	}

	// Must have at least one digit somewhere
	if (!sawDigit) return false;

	// "." or "+." etc are rejected by sawDigit check
	return true;
}

// Correct integer checker
bool is_integer(const std::string& src) {
	if (src.empty()) return false;

	size_t i = 0;
	if (src[0] == '-' || src[0] == '+') i = 1;
	if (i == src.size()) return false; // only sign

	for (; i < src.size(); ++i) {
		unsigned char ch = (unsigned char)src[i];
		if (!std::isdigit(ch)) return false;
	}
	return true;
}

// Is_alpha helpers (use std::isalpha with unsigned char)
bool is_alpha(const std::string& src) {
	if (src.empty()) return false;
	return std::isalpha((unsigned char)src[0]) != 0;
}
bool is_alpha(const char* src) {
	if (!src || *src == '\0') return false;
	return std::isalpha((unsigned char)*src) != 0;
}
bool is_alpha(const char& src) {
	return std::isalpha((unsigned char)src) != 0;
}

// Is_vident: valid identifier: starts with letter or '_' and rest are letters/digits/_
// Returns false if it starts with a digit or is empty
bool is_vident(const std::string& src) {
	if (src.empty()) return false;

	// first char must be letter or underscore (not a digit or '-')
	unsigned char first = (unsigned char)src.at(0);
	if (first == '-' || std::isdigit(first)) return false;
	if (!(std::isalpha(first) || first == '_')) return false;

	// Other characters can be integers
	for (size_t i = 1; i < src.size(); i++) {
		unsigned char ch = (unsigned char)src.at(i);
		if (!(std::isalpha(ch) || std::isdigit(ch) || ch == '_')) return false;
	}

	// Return true if not returning otherwise
	return true;
}
