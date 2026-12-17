#ifndef IO_H
#define IO_H

#include "libk.h"

/* Read a byte from an x86 I/O port. */
static inline uint8_t	inb(uint16_t port)
{
	uint8_t	ret;

	__asm__ volatile ("inb %1, %0" : "=a"(ret) : "Nd"(port));
	return ret;
}

/* Write a byte to an x86 I/O port. */
static inline void	outb(uint16_t port, uint8_t val)
{
	__asm__ volatile ("outb %0, %1" : : "a"(val), "Nd"(port));
}

/* Write a 16-bit word to an x86 I/O port. */
static inline void	outw(uint16_t port, uint16_t val)
{
	__asm__ volatile ("outw %0, %1" : : "a"(val), "Nd"(port));
}

#endif
