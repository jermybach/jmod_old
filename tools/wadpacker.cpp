#include "../src/w_wad.h"

#include <cstring>
#include <cstdio>
#include <iostream>
#include <filesystem>
#include <tuple>

typedef struct {
    char name[WAD_FILENAME_LENGTH];
    void* memory;
} FilenameMemoryPair_t;

int main(int argc, char* argv[]) 
{
    char* output_dir = NULL;//"output.jwad";
    char* input_dir = NULL;

    for (int i = 1; i < argc; i++) {

        if (strcmp(argv[i], "-o") == 0) {
            if (argc >= (i + 1)) {
                output_dir = argv[i + 1];
                continue;
            }
        }
        else {
            input_dir = argv[i];
        }
    }

    

    if (output_dir == NULL || input_dir == NULL) {
        printf("Error: No input or output folder specified.\n");
        exit(-1);
    }

    std::cout << "Exporting " << input_dir << " to " << output_dir << std::endl;

    std::vector<char[WAD_FILENAME_LENGTH]> filenames;
    std::vector<void*> data_allocations;
    
    struct wadbuffer_s* wadbuffer = W_CreateEmptyWadBuffer();

    for (auto& entry : std::filesystem::directory_iterator(input_dir)) {
        
        if (entry.is_directory() == false) {
            std::cout << "Packing " << entry.path().filename().string().c_str() << std::endl;

            FILE* in = fopen(entry.path().string().c_str(), "rb");
            fseek(in, 0, SEEK_END);
            
            size_t len = ftell(in);

            void* buffer = malloc(len + 1);
            ((char*)buffer)[len] = 0; // NULL terminator isn't specified in w_wad.h, but is necessary seperator when retrieving bytes
            // when loading bytes from a completely cached wad
            rewind(in);

            fread(buffer, len, 1, in);

            fclose(in);
            char nameToWrite[WAD_FILENAME_LENGTH];
            memcpy(nameToWrite, entry.path().filename().string().c_str(), WAD_FILENAME_LENGTH);

            W_WadBufferAddLump(wadbuffer, len + 1, nameToWrite, buffer);
            
            data_allocations.push_back(buffer);
        }
    }

    W_WadBufferExportToFile(wadbuffer, output_dir);

    printf("Compilation successful.\n");
    return 0;
}
