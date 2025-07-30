#include "stdint.h"
#include "stddef.h"
#include "stdio.h"
#include "stdlib.h"
#include "stdbool.h"
#include "main.h"

internal int indexOf(char *src, char test)
{
	int index = 0;
	while(*src)
	{
		if(*src == test) return(index);
		index++;
		src++;
	}

	return(-1);
}

typedef struct file_content
{
	u64 size;
	u8 *buffer;
} file_content;

typedef struct data_buffer
{
	u64 size;
	u8 *buffer;
} data_buffer;

typedef struct symbol_entry
{
	int nameLength;
	char *name;

	int value;
	int address;
	int endAddress;
} symbol_entry;

symbol_entry symbolEntry(int nameLength, char *name, int value, int address, int endAddress)
{

	symbol_entry result = {0};
	result.nameLength = nameLength;
	result.name = name;
	result.value = value;
	result.address = address;
	result.endAddress = endAddress;
	return(result);
}

typedef struct symbol_list
{
	int count;
	symbol_entry entries[64];

	struct symbol_list *next;
} symbol_list;

typedef struct symbol_table
{
	int count;
	symbol_list head;
	int freeAddressRanges[64][2];
	symbol_list *nextFree;
} symbol_table;

internal symbol_table initializeSymbolTable(memory_arena *arena)
{
	symbol_table result = {0};
	result.count = 1;
	symbol_list *head = &result.head;

	head->entries[head->count++] = symbolEntry(2, "SP", 0, 0, 0x0);
	head->entries[head->count++] = symbolEntry(3, "LCL", 0, 1, 0x1);
	head->entries[head->count++] = symbolEntry(3, "ARG", 0, 2, 0x2);
	head->entries[head->count++] = symbolEntry(4, "THIS", 0, 3, 0x3);
	head->entries[head->count++] = symbolEntry(4, "THAT", 0, 4, 0x4);

	head->entries[head->count++] = symbolEntry(2, "R0", 0, 0, 0x0);
	head->entries[head->count++] = symbolEntry(2, "R1", 0, 1, 0x1);
	head->entries[head->count++] = symbolEntry(2, "R2", 0, 2, 0x2);
	head->entries[head->count++] = symbolEntry(2, "R3", 0, 3, 0x3);
	head->entries[head->count++] = symbolEntry(2, "R4", 0, 4, 0x4);
	head->entries[head->count++] = symbolEntry(2, "R5", 0, 5, 0x5);
	head->entries[head->count++] = symbolEntry(2, "R6", 0, 6, 0x6);
	head->entries[head->count++] = symbolEntry(2, "R7", 0, 7, 0x7);
	head->entries[head->count++] = symbolEntry(2, "R8", 0, 8, 0x8);
	head->entries[head->count++] = symbolEntry(2, "R9", 0, 9, 0x9);
	head->entries[head->count++] = symbolEntry(3, "R10", 0, 10, 0xa);
	head->entries[head->count++] = symbolEntry(3, "R11", 0, 11, 0xb);
	head->entries[head->count++] = symbolEntry(3, "R12", 0, 12, 0xc);
	head->entries[head->count++] = symbolEntry(3, "R13", 0, 13, 0xd);
	head->entries[head->count++] = symbolEntry(3, "R14", 0, 14, 0xe);
	head->entries[head->count++] = symbolEntry(3, "R15", 0, 15, 0xf);

	head->entries[head->count++] = symbolEntry(6, "SCREEN", 0, 0x4000, 0x5fff);
	head->entries[head->count++] = symbolEntry(3, "KBD", 0, 0x6000, 0x6001);
	
	result.freeAddressRanges[0][0] = 0x10; 
	result.freeAddressRanges[0][1] = 0x3fff;
	result.nextFree = head;

	return(result);
}

internal int getNextFreeAddress(symbol_table *table)
{
	int result = 0;
	result = table->freeAddressRanges[0][0];
	table->freeAddressRanges[0][0] = table->freeAddressRanges[0][0] + 1;
	return(result);
}

internal symbol_entry *getSymbol(symbol_table *table, int symbolNameLength, char *symbolName)
{
	symbol_list *head = &table->head;

	do
	{
		int symbolIndex;
		for(symbolIndex = 0; symbolIndex < ArrayCount(head->entries); ++symbolIndex)
		{
			symbol_entry *test = head->entries + symbolIndex;
			if(test->nameLength < symbolNameLength) continue;
			if(strncmp(test->name, symbolName, test->nameLength) == 0)
			{
				return(test);
			}
		}
		head = head->next;
	} while(head);

	return(0);
}

internal void addSymbol(memory_arena *arena, symbol_table *table, symbol_entry symbol)
{
	symbol_list *head = &table->head;
	symbol_list *prev = head;
	do
	{
		int symbolIndex = 0;
		for(symbolIndex = 0; symbolIndex < ArrayCount(head->entries); ++symbolIndex)
		{
			symbol_entry *test = head->entries + symbolIndex;
			if(test->nameLength == 0) break;
			if(strncmp(test->name, symbol.name, test->nameLength) == 0)
			{
				return;
			}
		}
		prev = head;
		if(head->count < ArrayCount(head->entries)) break;
		if(!head->next) break;
		head = head->next;
	} while(head);

	symbol_list *free = 0;
	if(head)
	{
		free = head;
	}
	else
	{
		head = pushStruct(arena, symbol_list);
		prev->next = head;
		free = head;
	}
	if(free->count >= ArrayCount(free->entries))
	{
		free->next = pushStruct(arena, symbol_list);
		free = free->next;
		table->nextFree = free;
	}

	free->entries[free->count++] = symbol;
}

internal file_content readFile(char *fileName)
{
	file_content result = {0};
	FILE *srcFile = fopen(fileName, "r");

	if(srcFile)
	{
		fseek(srcFile, 0, SEEK_END);
		u64 fileSize = ftell(srcFile);
		fseek(srcFile, 0, SEEK_SET);

		char *fileData = (char *)malloc(fileSize);

		if(fileData)
		{
			int bytesRead = fread(fileData, sizeof(char), fileSize, srcFile);
			if(bytesRead > 0)
			{
				result.size = fileSize;
				result.buffer = fileData;
			}
			else
			{
				fileSize = 0;
				free(fileData);
			}
		}

		fclose(srcFile);
	}

	return(result);
}

internal data_buffer removeWhitespaceAndComments(memory_arena *arena, u64 size, u8 *buffer)
{
	data_buffer result = {0};
	result.buffer = pushArray(arena, char, size);
	result.size = size;

	u64 destIndex = 0;
	u64 bufferIndex = 0;
	for(bufferIndex = 0; bufferIndex < size; ++bufferIndex)
	{
		char test = buffer[bufferIndex];
		if(!test) break;
		while(test == ' ')
		{
			test = buffer[++bufferIndex];
		}

		if(test == '/')
		{
			if(buffer[bufferIndex + 1] == '/')
			{
				while(test != '\n' && test != '\r')
				{
					if(!test) break;
					test = buffer[++bufferIndex];
				}
			}
		}
		if(test != '\t')
		{
			result.buffer[destIndex++] = test;
		}
	}

	result.size = destIndex + 1;


	return(result);
}

internal void 
parseSymbols(memory_arena *arena, symbol_table *symbolTable, data_buffer srcContent, int *lineCount)
{
	int contentIndex = 0;
	char *buffer = srcContent.buffer;
	symbol_entry *labelSymbol = 0;
	for(contentIndex = 0; contentIndex < srcContent.size; ++contentIndex)
	{
		char *str = buffer + contentIndex;
		int eol = indexOf(str, '\n');
		if(eol > 0)
		{
			{
				char temp[256] = {0};
				memcpy(temp, str, eol);
				printf("%s\n", temp);
			}
			char test = str[0];
			char nextTest = str[1];

			if(test == '@')
			{
				char *symbolName = str + 1;
				if(nextTest >= 'A' && nextTest <= 'z')
				{
					char *name = pushArray(arena, char, eol + 1);
					memcpy(name, str + 1, eol - 1);
					symbol_entry *target = getSymbol(symbolTable, eol - 1, symbolName);
					if(!target)
					{
						int entryAddress = getNextFreeAddress(symbolTable);
						symbol_entry entry = symbolEntry(eol - 1, name, 0, entryAddress, entryAddress);

						addSymbol(arena, symbolTable, entry);
					}
						
					if(labelSymbol)
					{
						labelSymbol->address = *lineCount;
						labelSymbol->endAddress = *lineCount;
						labelSymbol = 0;
					}
				}
				(*lineCount)++;
			}
			else if(test == '(')
			{
				char *symbolName = str + 1;
				int end = indexOf(symbolName, ')');
				if(end > 0)
				{
					symbol_entry *target = getSymbol(symbolTable, end, symbolName);
					if(!target)
					{
						char *name = pushArray(arena, char, end + 1);
						memcpy(name, symbolName, end);
						symbol_entry symbol = symbolEntry(end, name, 0, *lineCount, *lineCount);

						addSymbol(arena, symbolTable, symbol);
					}

					labelSymbol = target;
				}
			}
			else
			{
				(*lineCount)++;
			}

			contentIndex += eol;
		}
	}

}

int main(int argCount, char **args)
{
	if(argCount <= 1)
	{
		printf("hack_asm Usage: [FILE]\n");
	}
	else
	{
		size_t permanentMemorySize = 64 * 1024 * 1024;
		u8 *permanentMemory = (u8 *)malloc(permanentMemorySize);
		memset(permanentMemory, 0, permanentMemorySize);

		memory_arena arena = initializeArena(permanentMemorySize, permanentMemory);

		char *targetFileName = args[1];
		file_content srcContent = readFile(targetFileName);
		if(srcContent.size > 0)
		{
			data_buffer firstParse = removeWhitespaceAndComments(&arena, srcContent.size, srcContent.buffer);

			symbol_table symbolTable = initializeSymbolTable(&arena);
			int lineCount = 0;
			parseSymbols(&arena, &symbolTable, firstParse, &lineCount);

			//final parsing
			{
				int destIndex = 0;
				u16 destBuffer[64] = {0};
				char *buffer = firstParse.buffer;
				int bufferIndex  = 0;
				for(bufferIndex = 0; bufferIndex < firstParse.size; ++bufferIndex)
				{
					char *str = buffer + bufferIndex;
					int eol = indexOf(str, '\n');
					if(eol > 0)
					{
						char test = str[0];
						if(test != '(')
						{

							if(test == '@')
							{
								symbol_entry *symbol = getSymbol(&symbolTable, eol - 1, str + 1);
								u16 address = (u16)symbol->address & 0xf;
								destBuffer[destIndex++] = address;
							}
							else
							{
								int setter = indexOf(str, '=');
								int otherDelim = indexOf(str, ';');
								u16 header = ((1 << 3) - 1) << 13;
								u16 d = 0;
								int leftOperand = 0;
								for(leftOperand = 0; leftOperand < setter; ++leftOperand)
								{
									char testStr = str[leftOperand];
									if(testStr == 'M')
									{
										d |= (1 << 0);
										if(setter > 0)
										{
											char *eval = str + setter + 1;
											int abab = 0;
										}
									}
									else if(testStr == 'D')
									{
										d |= (1 << 1);
									}
									else if(testStr == 'A')
									{
										d |= (1 << 2);
									}
								}

								if(otherDelim < eol)
								{
									int rightOperand = 0;
								}

							}
						}
						bufferIndex += eol;
					}
				}
			}
			int ababab = 0;
		}
		else
		{
		}
	}
	return(0);
}
