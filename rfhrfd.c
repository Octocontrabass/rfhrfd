#include <inttypes.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

static uint_fast32_t get32( FILE * f )
{
    uint8_t a[4];
    fread( a, 1, 4, f );
    return (uint_fast32_t)a[0] | ((uint_fast32_t)a[1] << 8) | ((uint_fast32_t)a[2] << 16) | ((uint_fast32_t)a[3] << 24);
}

int main( int argc, char ** argv )
{
    if( argc != 3 )
    {
        printf( "Usage: %s file.rfh file.rfd\n", argv[0] );
        return 0;
    }
    FILE * header = fopen( argv[1], "rb" );
    FILE * data = fopen( argv[2], "rb" );
    if( !header || !data )
    {
        printf( "try again?\n" );
        return 0;
    }
    while( true )
    {
        uint_fast32_t length = get32( header );
        get32( header ); // unknown
        uint_fast32_t compressed = get32( header );
        uint_fast32_t size = get32( header );
        uint_fast32_t offset = get32( header );
        if( feof( header ) ) return 0;
        char * name = malloc( length + 1 );
        if( !name ) return 0;
        fread( name, 1, length, header );
        if( feof( header ) ) return 0;
        name[length] = '\0';
        FILE * file = fopen( name, "wb" ); // todo: avoid writing arbitrary files
        free( name );
        if( !file ) return 0;
        fseek( data, offset, SEEK_SET );
        uint8_t * input = malloc( size );
        if( !input ) return 0;
        fread( input, 1, size, data );
        if( compressed )
        {
            uint_fast32_t osize = (uint_fast32_t)input[0] | ((uint_fast32_t)input[1] << 8) | ((uint_fast32_t)input[2] << 16) | ((uint_fast32_t)input[3] << 24);
            uint8_t * output = malloc( osize );
            if( !output ) return 0;
            uint_fast32_t i = 0x808;
            uint_fast32_t o = 0;
            uint8_t x = input[4];
            uint8_t b = input[5];
            while( true )
            {
                if( i >= size ) break;
                if( o >= osize ) break;
                for( int j = 0; j < 8; j++ )
                {
                    int temp = x * 4 + !!(input[i] & (1 << j)) * 2 + 0x408;
                    x = input[temp];
                    b = input[temp + 1];
                    if( !b )
                    {
                        output[o++] = x;
                        x = input[4];
                        b = input[5];
                        if( o >= osize ) break;
                    }
                }
                i++;
            }
            fwrite( output, 1, osize, file );
            free( output );
        }
        else
        {
            fwrite( input, 1, size, file );
        }
        free( input );
        fclose( file );
    }
    return 0;
}
