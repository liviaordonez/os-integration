#include "exec.h"
#include "input.h"

#include "util/string.h"

#include <errno.h>    // to dump error message
#include <stdio.h>    // to print output
#include <sys/wait.h> // for waitpid

int do_shell()
{
    while (1)
    {
        fprintf(stdout, "> ");

        if (fgets(input_buffer, BUFFER_SIZE, stdin) == NULL) break;
        char *command = NULL;
        long command_length = strlen(input_buffer);

        // clean the messy input string up
        command_length = handle_user_input(input_buffer, command_length, &command);

        if (command_length < 0 || command_length == 0)
        {
            userinput_reset();
            continue;
        }

        if (strcmp(command, "exit") == 0)
        {
            // we have reached the end! exit out of the main loop
            userinput_reset();
            break;
        }

        // tokenize input... (num_)tokens are a field of the input.h header
        num_tokens = tokenize_input(command, command_length, &tokens);

        pid_t child_pid = execute_process(command, tokens);
        if (child_pid == -1)
        {
            // this is our child returning from a bad input!
            fprintf(stderr, "Could not execute command \"%s\"...\n", command);
            return -1;
        }
        else
        {
            int stat_loc;
            waitpid(child_pid, &stat_loc, 0);
        }

        userinput_reset();
    }

    return 0;
}

void system_setup()
{
    userinput_init();
    exec_init("PATH=/bin:/usr/bin/");
}

void system_cleanup()
{
    userinput_cleanup();
    exec_cleanup();
}

int main(int argc, char **argv)
{
    system_setup();
    int to_ret = do_shell();
    system_cleanup();

    return to_ret;
}
