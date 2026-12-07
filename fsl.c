#include <fsl.h>

int DEBUG = 0;

string COMPILE_CMD[300];
int COMPILE_ARGC;

const string COMPILER_FLAGS[] = {
    "/usr/bin/gcc",
    "-ffunction-sections",
    "-fdata-sections",
    "-nostdlib",
    "-ffreestanding",
    "-fno-ident",
    "-fno-unwind-tables",
    "-fno-asynchronous-unwind-tables",
    "-fno-stack-protector",
    "-fno-builtin",
    "-c",
    NULL
};

string LINKER_CMD[300];
int LINKER_ARGC;

string LD_LINKER_FLAGS[] = {
    "/usr/bin/ld",
	"--no-relax",
    "--build-id=none",
    "--gc-sections",
    "-o",
    NULL
};

static void __execute(char *app, char **args) 
{ 
	if(!app || !args) 
		return; 
 
	long pid = __syscall__(0, 0, 0, -1, -1, -1, _SYS_FORK); 
 
	if(pid == 0) 
	{ 
		__syscall__((long)app, (long)args, 0, -1, -1, -1, _SYS_EXECVE); 
	} else if(pid > 0) { 
		long ret = __syscall__(pid, 0, 0, -1, -1, -1, _SYS_WAIT4);
	} else { 
		__syscall__(1, (long)"fork error\n", 7, -1, -1, -1, _SYS_WRITE); 
	} 
}

public int entry(int argc, string argv[])
{
    if(argc < 3)
    {
        _printf("[ x ] Error, Invalid arguments provided\nUsage %s <input_file> <opt> <output_file> <?flags>\nUse --help for help!\n", argv[0]);
        return 1;
    }

    if(array_contains_str((array)argv, "--debug") > -1)
        DEBUG = 1;

    int cc_pos = 0;
    if((cc_pos = array_contains_str((array)argv, "--cc")) > -1)
    {
        COMPILE_CMD[COMPILE_ARGC++] = argv[cc_pos + 1];
        for(int i = 1; COMPILER_FLAGS[i] != NULL; i++)
            COMPILE_CMD[COMPILE_ARGC++] = COMPILER_FLAGS[i];
    } else {
        for(int i = 0; COMPILER_FLAGS[i] != NULL; i++)
            COMPILE_CMD[COMPILE_ARGC++] = COMPILER_FLAGS[i];
    }

    int cflags = 0;
    if((cflags = array_contains_str((array)argv, "--cflags")) > -1)
    {
        for(int i = cflags + 1; i < argc; i++)
        {
            if(str_startswith(argv[i], "--") || str_endswith(argv[i], ".c"))
                break;

            COMPILE_CMD[COMPILE_ARGC++] = argv[i];
        }
    }

    for(int i = 0; i < argc; i++)
        if(str_endswith(argv[i], ".c"))
            COMPILE_CMD[COMPILE_ARGC++] = argv[i];

    COMPILE_CMD[COMPILE_ARGC++] = NULL;

    // Execute Compile Here

    if(DEBUG)
    {
        println("COMPILE CMD: ");
        for(int i = 0; COMPILE_CMD[i] != NULL; i++) {
            print(COMPILE_CMD[i]), print(" ");
        }
        
        println(NULL);
    }

    __execute(COMPILE_CMD[0], COMPILE_CMD);
    if(array_contains_str((array)argv, "-c") > -1)
        return 0;

    int ld_pos = 0;
    if((ld_pos = array_contains_str((array)argv, "--ld")) > -1)
    {
        LINKER_CMD[LINKER_ARGC++] = argv[ld_pos + 1];
        for(int i = 1; LD_LINKER_FLAGS[i] != NULL; i++)
            LINKER_CMD[LINKER_ARGC++] = LD_LINKER_FLAGS[i];
    } else {
        for(int i = 0; LD_LINKER_FLAGS[i] != NULL; i++)
            LINKER_CMD[LINKER_ARGC++] = LD_LINKER_FLAGS[i];
    }

    int bin_pos = 0;
    if((bin_pos = array_contains_str((array)argv, "-o")) > -1)
        LINKER_CMD[LINKER_ARGC++] = argv[bin_pos + 1];

    for(int i = 0; i < argc; i++) {
        if(str_endswith(argv[i], ".c")) {
            int sz = __get_size__(argv[i]) - 1;
            argv[i][sz - 1] = 'o';
            LINKER_CMD[LINKER_ARGC++] = argv[i];
        }
    }

    if(array_contains_str((array)argv, "--nofsl") == -1)
    {
        LINKER_CMD[LINKER_ARGC++] = "/usr/lib/loader.o";
        LINKER_CMD[LINKER_ARGC++] = "/usr/lib/libfsl.a";
    }

    int ldflags = 0;
    if((ldflags = array_contains_str((array)argv, "--ldflags")) > -1)
    {
        for(int i = ldflags + 1; i < argc; i++)
        {
            if(str_startswith(argv[i], "--") || str_endswith(argv[i], ".c"))
                break;

            LINKER_CMD[LINKER_ARGC++] = argv[i];
        }
    }

    LINKER_CMD[LINKER_ARGC++] = NULL;
    __execute(LINKER_CMD[0], LINKER_CMD);

    if(DEBUG)
    {
        println("LINKER CMD: ");
        for(int i = 0; LINKER_CMD[i] != NULL; i++) {
            print(LINKER_CMD[i]), print(" ");
        }

        println(NULL);
    }

    char *RM_FILES[255];
    int rmf = 0;

    RM_FILES[rmf++] = "/usr/bin/rm";
    RM_FILES[rmf++] = "-rf";
    for(int i = 0; i < argc; i++)
    {
        if(str_endswith(argv[i], ".o")) {
            RM_FILES[rmf++] = argv[i];
        }
    }

    __execute(RM_FILES[0], RM_FILES);
    return 0;
}