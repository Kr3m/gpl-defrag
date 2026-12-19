#include <setjmp.h>
#include <stddef.h>
#include <stdint.h>

extern jmp_buf fuzz_drop;

int LLVMFuzzerTestOneInput( const uint8_t *data, size_t size );

extern const uint8_t *fuzz_data;
extern size_t fuzz_size;

void Fuzz_FreeFiles( void );
