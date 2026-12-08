#include <common/common.h>

typedef unsigned long long SafeInt;

char seed[500];
SafeInt password_start = 0;
SafeInt password_length = 0;
SafeInt seed_len = 0;

SafeInt get_offset(SafeInt index) {
	if (index < seed_len)
		return 0;
	index -= seed_len;

	SafeInt offset = 1;
	while (index >= offset) {
		index -= offset;
		offset++;
	}
	return offset;
}

char get_char(SafeInt index) {
	SafeInt offset = get_offset(index);
	if (offset <= 0)
		return seed[index];
	SafeInt read_start = (offset * (offset - 1)) / 2;
	SafeInt read_i = index - (read_start + seed_len);
	return get_char(offset + (offset - 1) - (read_i + 1));
}

int main() {
	FileReader fileReader = FileReader_getInput();
	FileReader_readUntilDelim(&fileReader, "\n");
	sscanf(fileReader.readBuffer, "Seed: %s", seed);
	seed_len = strlen(seed);
	FileReader_readUntilDelim(&fileReader, "\n");
	sscanf(fileReader.readBuffer, "Password start: %i", &password_start);
	FileReader_readUntilDelim(&fileReader, "\n");
	sscanf(fileReader.readBuffer, "Password length: %i", &password_length);

	password_start += 100000000000000llu;

	printf("Password: ");
	for (int i = 0; i < password_length; i++) {
		printf("%c", get_char(password_start + i - 1));
	}
	printf("\n");
}