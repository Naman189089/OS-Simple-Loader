#include "loader.h"

Elf32_Ehdr *ehdr;
Elf32_Phdr *phdr;
int fd;
typedef int (*entry_fn_t)(void);  // define a function pointer type

/*
 * release memory and other cleanups
 */
void loader_cleanup() {
  // TODO: free any allocated memory if needed
  //closing file descriptor
  if (fd > 0)
  close(fd);
  //pointing ehdr to null
  if (ehdr)
  {
    ehdr = NULL;
  }
  //pointing phdr to null
  if (phdr)
  {
    phdr = NULL;
  }
}

/*
 * Load and run the ELF executable file
 */
void load_and_run_elf(char** argv) {

  // =========================================================================
  // 1. Load entire binary content into the memory from the ELF file
  // =========================================================================
  
  //creating file descriptor
  fd = open(argv[1], O_RDONLY);
  if (fd < 0) {
    perror("couldn't open the file");
    exit(1);
  }

  //obtaining the size of the elf file and reading into the memory
  off_t elf_size = lseek(fd, 0, SEEK_END);
  char *buffer = malloc(elf_size);
  lseek(fd, 0, SEEK_SET);
  ssize_t bytes_read_elf = read(fd, buffer, elf_size); 
  
  //if there is an error reading the elf file
  if(bytes_read_elf == -1){
    printf("Error in reading the ELF file");
    free(buffer);
    return;
  }
  // =========================================================================
  // 2. Parse ELF header and program headers (PHDR table)
  //    → Find PT_LOAD segment that contains the entrypoint
  // =========================================================================

  //ehdr points to the start of elf header.
  ehdr = (Elf32_Ehdr *) buffer;
  char* temp = buffer + ehdr->e_phoff;
  Elf32_Phdr entry_segment;
  int found = 0;

  //finding the segment that has the entrypoint.
  for (int i = 0; i < ehdr->e_phnum; i++) 
  {
    phdr = (Elf32_Phdr *) temp; //phdr points to the current program header
    if (phdr->p_type == PT_LOAD)
    {
      if (ehdr->e_entry >= phdr->p_vaddr &&
          ehdr->e_entry < phdr->p_vaddr + phdr->p_memsz) //checking if the current program headers segment has the entry point.
      {
        entry_segment = *phdr;
        found = 1;
        break;
      }
    }
    temp += ehdr->e_phentsize; //increasing the temp pointer to point to the next program header.
  }

  //we didnt find the semgent containing the entrypoint
  if (!found) {
    fprintf(stderr, "couldn't find PT_LOAD segment containing entrypoint\n");
    exit(1);
  }

  // =========================================================================
  // 3. Allocate memory using mmap for the segment (size = p_memsz)
  //    → Copy content from ELF buffer into allocated memory
  // =========================================================================

  //allocating memory for the segment.
  void *start = mmap(NULL, entry_segment.p_memsz, PROT_READ | PROT_WRITE | PROT_EXEC,
                   MAP_PRIVATE | MAP_ANONYMOUS, 0, 0);

  //mappoing failed.
  if (start == MAP_FAILED) {
      perror("mmap failed");
      exit(1);
  }

  //going to that offset.
  lseek(fd, entry_segment.p_offset, SEEK_SET);
  if (read(fd, start, entry_segment.p_filesz) != (ssize_t)entry_segment.p_filesz) {
      perror("reading segment for mmap");
      exit(1);
  }

  // calculate the address of the entry point
  uint32_t offset = ehdr->e_entry - entry_segment.p_vaddr;
  void* entrypoint = (char*)start + offset;

  //calling the result.
  entry_fn_t start_fn = (entry_fn_t)entrypoint;  
  int result = start_fn();
  printf("User _start return value = %d\n", result);
  close(fd);

  //cleaning up local variables
  if (start != MAP_FAILED)
  {
    munmap(start, entry_segment.p_memsz);
  }
  if (entrypoint != NULL)
  entrypoint = NULL;
  if (temp != NULL)
  entrypoint = NULL;
  if (buffer != NULL)
  entrypoint = NULL;
}