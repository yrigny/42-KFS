#ifndef SHELL_H
#define SHELL_H

void	help(void);
void	stack_dump(void);
void	halt(void);
void	reboot(void);
int		shell_execute(const char *cmd);

#endif
