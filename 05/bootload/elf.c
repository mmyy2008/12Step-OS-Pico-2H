#include "defines.h"
#include "elf.h"
#include "lib.h"

/* ELF header (32-bit ELF; long is 4 bytes and short is 2 bytes on Arm) */
struct elf_header {
  struct {
    unsigned char magic[4];     /* Magic number: 0x7f 'E' 'L' 'F' */
    unsigned char class;        /* 32-bit / 64-bit */
    unsigned char format;       /* Endianness */
    unsigned char version;      /* ELF format version */
    unsigned char abi;          /* OS type */
    unsigned char abi_version;  /* OS version */
    unsigned char reserve[7];   /* Reserved (unused) */
  } id;
  short type;                   /* File type */
  short arch;                   /* CPU type */
  long version;                 /* ELF format version */
  long entry_point;             /* Start address */
  long program_header_offset;   /* Position of the program header table */
  long section_header_offset;   /* Position of the section header table */
  long flags;                   /* Flags */
  short header_size;            /* Size of the ELF header */
  short program_header_size;    /* Size of one program header */
  short program_header_num;     /* Number of program headers */
  short section_header_size;    /* Size of one section header */
  short section_header_num;     /* Number of section headers */
  short section_name_index;     /* Section that holds the section names */
};

/* Program header */
struct elf_program_header {
  long type;          /* Segment type */
  long offset;        /* Position in the file */
  long virtual_addr;  /* Virtual address (VA) */
  long physical_addr; /* Physical address (PA) */
  long file_size;     /* Size in the file */
  long memory_size;   /* Size in memory */
  long flags;         /* Flags */
  long align;         /* Alignment */
};

/* Check the ELF header */
static int elf_check(struct elf_header *header)
{
  if (memcmp(header->id.magic, "\x7f" "ELF", 4))
    return -1;

  if (header->id.class   != 1) return -1; /* ELF32 */
  if (header->id.format  != 1) return -1; /* Little endian (the book: 2 = big endian) */
  if (header->id.version != 1) return -1; /* version 1 */
  if (header->type       != 2) return -1; /* Executable file */
  if (header->version    != 1) return -1; /* version 1 */

  /* Arm (EM_ARM = 40). The book checks for H8/300 (46) or H8/300H (47) */
  if (header->arch != 40) return -1;

  return 0;
}

/* Load segment by segment */
static int elf_load_program(struct elf_header *header)
{
  int i;
  struct elf_program_header *phdr;

  for (i = 0; i < header->program_header_num; i++) {
    /* Get the program header */
    phdr = (struct elf_program_header *)
      ((char *)header + header->program_header_offset +
       header->program_header_size * i);

    if (phdr->type != 1) /* Loadable segment (PT_LOAD)? */
      continue;

    /* For now, print the segment information instead of loading it */
    putxval(phdr->offset,        6); puts(" ");
    putxval(phdr->virtual_addr,  8); puts(" ");
    putxval(phdr->physical_addr, 8); puts(" ");
    putxval(phdr->file_size,     5); puts(" ");
    putxval(phdr->memory_size,   5); puts(" ");
    putxval(phdr->flags,         2); puts(" ");
    putxval(phdr->align,         2); puts("\n");
  }

  return 0;
}

/* Parse an ELF file */
int elf_load(char *buf)
{
  struct elf_header *header = (struct elf_header *)buf;

  if (elf_check(header) < 0) /* Check the ELF header */
    return -1;

  if (elf_load_program(header) < 0) /* Load segment by segment */
    return -1;

  return 0;
}
