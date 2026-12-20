/* Copyright (C) 2020 fosslinux
 * This file is part of mescc-tools
 *
 * mescc-tools is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * mescc-tools is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with mescc-tools.  If not, see <http://www.gnu.org/licenses/>.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "M2libc/bootstrappable.h"

#define MAX_STRING 4096

int verbose;

/* The bootstrap kernel provides chdir but not stat. Probe once per invocation. */
int is_directory(char* dest, char* path)
{
	int isdirectory = FALSE;
	int dest_len = strlen(dest);
	require(0 < dest_len, "Provide a destination file\n");
	if(match(dest, "."))
	{
		isdirectory = TRUE;
	}
	if(dest[dest_len - 1] == '/')
	{
		isdirectory = TRUE;
	}
	if(isdirectory) return TRUE;

	char* cwd = calloc(MAX_STRING, sizeof(char));
	require(cwd != NULL, "Out of memory\n");
	getcwd(cwd, MAX_STRING);
	require(cwd[0] != 0, "getcwd() failed\n");
	if(dest[0] != '/')
	{
		require(strlen(cwd) + strlen(dest) + 2 <= MAX_STRING, "Destination too long\n");
		strcpy(path, cwd);
		strcat(path, "/");
		strcat(path, dest);
		dest = path;
	}
	if(chdir(dest) == 0)
	{
		/* A successful chdir may be a no-op on a bootstrap kernel. */
		path[0] = 0;
		getcwd(path, MAX_STRING);
		require(path[0] != 0, "getcwd() failed\n");
		isdirectory = !match(cwd, path);
		require(chdir(cwd) == 0, "Cannot restore working directory\n");
	}
	free(cwd);
	return isdirectory;
}

void copy_file(char* source, char* dest)
{
	if(verbose)
	{
		fputs("'", stdout);
		fputs(source, stdout);
		fputs("' -> '", stdout);
		fputs(dest, stdout);
		fputs("'\n", stdout);
	}

	FILE* fsource = fopen(source, "r");
	if(fsource == NULL)
	{
		fputs("Error opening source file ", stderr);
		fputs(source, stderr);
		fputc('\n', stderr);
		exit(EXIT_FAILURE);
	}
	FILE* fdest = fopen(dest, "w");
	if(fdest == NULL)
	{
		fputs("Error opening destination file ", stderr);
		fputs(dest, stderr);
		fputc('\n', stderr);
		exit(EXIT_FAILURE);
	}

	int c = fgetc(fsource);
	while(c != EOF)
	{
		fputc(c, fdest);
		c = fgetc(fsource);
	}
	fclose(fsource);
	fclose(fdest);
}

int main(int argc, char** argv)
{
	/* Compact operands in place. The last one is the destination. */
	int count = 0;
	int i;
	for(i = 1; i < argc; i = i + 1)
	{
		if(match(argv[i], "-h") || match(argv[i], "--help"))
		{
			fputs("Usage: ", stdout);
			fputs(argv[0], stdout);
			fputs(" [-h | --help] [-V | --version] [-v | --verbose] source1 source2 sourcen destination\n", stdout);
			return EXIT_SUCCESS;
		}
		else if(match(argv[i], "-V") || match(argv[i], "--version"))
		{
			fputs("cp version 1.4.0\n", stdout);
			return EXIT_SUCCESS;
		}
		else if(match(argv[i], "-v") || match(argv[i], "--verbose")) verbose = TRUE;
		else
		{
			require(argv[i][0] != '-', "UNKNOWN_ARGUMENT\n");
			require(argv[i][0] != 0, "Empty file name\n");
			count = count + 1;
			argv[count] = argv[i];
		}
	}
	require(count >= 2, "Provide a source and destination\n");
	char* dest = argv[count];
	char* path = calloc(MAX_STRING, sizeof(char));
	require(path != NULL, "Out of memory\n");
	if(is_directory(dest, path))
	{
		int prefix = strlen(dest);
		require(prefix < MAX_STRING - 1, "Destination too long\n");
		strcpy(path, dest);
		if(path[prefix - 1] != '/')
		{
			path[prefix] = '/';
			prefix = prefix + 1;
		}
		for(i = 1; i < count; i = i + 1)
		{
			char* name = strrchr(argv[i], '/');
			if(name == NULL) name = argv[i];
			else name = name + 1;
			require(prefix + strlen(name) < MAX_STRING, "Destination too long\n");
			strcpy(path + prefix, name);
			copy_file(argv[i], path);
		}
	}
	else
	{
		require(count == 2, "Provide a directory destination for multiple source files\n");
		copy_file(argv[1], dest);
	}
	free(path);
	return EXIT_SUCCESS;
}
