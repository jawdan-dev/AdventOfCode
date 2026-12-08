#include <common/common.h>

char seed[500];
int password_start = 0;
int password_length = 0;
int seed_len = 0;

int get_offset(int index) {
	if (index < seed_len)
		return 0;
	index -= seed_len;

	int offset = 1;
	while (index >= offset) {
		index -= offset;
		offset++;
	}

	return offset;
}

char get_char(int index) {
	int offset = get_offset(index);
	if (offset <= 0)
		return seed[index];
	int read_start = (offset * (offset - 1)) / 2;
	int read_i = index - (read_start + seed_len);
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

	printf("Password: ");
	for (int i = 0; i < password_length; i++) {
		printf("%c", get_char(password_start + i - 1));
	}
	printf("\n");
}