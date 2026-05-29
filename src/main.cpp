#include <iostream>
#include "lexer.h"
#include "parser.h"
#include "codegen.h"
#include "ast.h"
#include <fstream>
#include <memory>
#include <sys/stat.h>
#include <direct.h>
#include <string>

using namespace std;

extern int yyparse();
extern FILE *yyin;
extern shared_ptr<ASTNode> root;

int main(int argc, char *argv[])
{
    if (argc < 2)
    {
        cerr << "Usage: " << argv[0] << " <source.bac>\n";
        return EXIT_FAILURE;
    }

    // Setup input path from arguments
    string inputFile = argv[1];
    
    // Manual Path Handling (Replacing std::filesystem)
    string pathStr = inputFile;
    size_t lastSlash = pathStr.find_last_of("\\/");
    string baseFilename = (lastSlash == string::npos) ? pathStr : pathStr.substr(lastSlash + 1);
    size_t lastDot = baseFilename.find_last_of(".");
    if (lastDot != string::npos) {
        baseFilename = baseFilename.substr(0, lastDot);
    }

    // Verify file extension
    if (inputFile.size() < 4 || inputFile.substr(inputFile.size() - 4) != ".bac")
    {
        cerr << "  Warning: Input file doesn't end in '.bac'\n";
    }

    // Open and verify input file
    yyin = fopen(inputFile.c_str(), "r");
    if (!yyin)
    {
        cerr << " Error: Could not open file " << inputFile << "\n";
        return EXIT_FAILURE;
    }

    cout << " Parsing " << inputFile << "...\n";

    // Parse input and generate code if successful
    if (yyparse() == 0 && root)
    {
        // Setup output directory using direct.h
        // This creates a folder named "output" in the current directory
        _mkdir("output");

        // Define output file paths
        string outputFile = "output/" + baseFilename + ".c";
        string outputExe = "output/" + baseFilename + ".exe";

        // Generate C code
        cout << "\n --- Generating Code ---\n";
        CodeGenerator codegen;
        codegen.generate(root, outputFile);
        cout << " Output written to `" << outputFile << "`\n";

        // Compile and run the generated code
        cout << "\n --- Compiling and Running ---\n";
        // Note: Using quotes around paths in case there are spaces
        string compileCmd = "gcc \"" + outputFile + "\" -o \"" + outputExe + "\"";
        string runCmd = "\"" + outputExe + "\"";
        
        cout << "Running: " << compileCmd << "...\n";
        system((compileCmd + " && " + runCmd).c_str());
    }
    else
    {
        cerr << " Parsing failed. Check syntax errors above.\n";
        fclose(yyin);
        return EXIT_FAILURE;
    }

    fclose(yyin);
    return EXIT_SUCCESS;
}