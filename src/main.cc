#include "vm/module.hh"
#include <fstream>

using namespace std;
using namespace hoihoi;

string open_file(const char* dir) {
    string src;
    ifstream file(dir);

    string line;
    while(getline(file, line))
        src += line + "\n";

    file.close();
    return src;
}

int main(int argc, char** argv) {
    if(argc != 2) return 1;

    Module module = Module();

    return module.execute(open_file(argv[1]));
}