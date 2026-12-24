#include "Linker.h"

void linkerConfig(const filesystem::path& file)
{
    ifstream inFile(file);
    string line;
    string parent = file.parent_path().string();
    if(!parent.empty())
    {
        parent.append("\\");
    }

    while(getline(inFile, line))
    {
        if(line.substr(0,7) == "stack: ")
        {
            stackKB = stoi(line.substr(7));
            stackKB /= 64;
            stackKB *= 64;
            stackKB = max(stackKB, 256);
        }
        else if(line.substr(0,8) == "msvcrt: ")
        {
            msvcrt = line.substr(8);
        }
        else if(line.substr(0,5) == "out: ")
        {
            line = line.substr(5);
            if(line[1] == ':')          output = line;
            else
            {
                output = parent;
                output.append(line);
            }
        }
        else if(line.substr(0,5) == "asm: ")
        {
            line = line.substr(5);
            if(line[1] == ':')          midput = line;
            else
            {
                midput = parent;
                midput.append(line);
            }
        }
        else if(!line.empty() && line.length() >= 3)
        {
            if(line[1] == ':')          files.push_back(line);
            else
            {

                files.push_back(parent);
                files.back().append(line);
            }
        }

    }
    inFile.close();
}

void pipeline()
{
    if(midput.empty())
    {
        srand ( static_cast<unsigned int>(time(nullptr)) );
        midput = TEMPFOLDER.string() + to_string(rand()) +".asm"; // NOLINT(*-msc50-cpp)
    }
    if(output.empty())
        output = replaceFileExtension(files[0]);

    vector<StmtPtr> tree = vector<StmtPtr>();
    for (const auto& file : files)
    {
        vector<string> programString;
        ifstream AppFile(file);
        string tempString;
        while (getline(AppFile, tempString, ';')) {
            programString.push_back(tempString+";\n");
        }
        AppFile.close();
        tempString.clear();
        tempString.shrink_to_fit();

        std::vector<Token> tokens;
        tokenize(programString, tokens, symbols);
        programString.clear();
        programString.shrink_to_fit();


        vector<StmtPtr> new_tree = evalStatements(tokens,0,tokens.size());
        tree.insert(tree.end(), std::make_move_iterator(new_tree.begin()), std::make_move_iterator(new_tree.end()));

        tokens.clear();
        tokens.shrink_to_fit();
    }
    for(size_t i =0; i  < tree.size();i ++){
        cout << tree[i]->to_string() << endl;
    }

//    globalRefs.emplace_back(nullptr, 0, INT_SIZE, IdentifierToken(LEN), 0);
 //   globalRefs.emplace_back(nullptr, 0, INT_SIZE, IdentifierToken(SIZEOF), 0);
   // globalRefs.emplace_back(nullptr, 0, STRPTR_SIZE, IdentifierToken(COPY), 0);
    //globalRefs.emplace_back(nullptr, 0, VOID_SIZE, IdentifierToken(CAST), 0);
    //for (const auto st : tree)
      //  if (st->getType() == FUNC_DEFINITION)
        //{
          //  const auto fns = dynamic_cast<Func*>(st);
            //globalRefs.emplace_back(nullptr, 0, fns->returns, fns->name, 0);
        //}

    //compile(tree, stackKB, midput, fasmdir.string(), msvcrt, libd.string());
    //for (const Statement* s : tree) delete s;

    //system((fasmdir.string() + "FASM.exe "+ midput + " " + output).c_str());
    for (const auto & entry : filesystem::directory_iterator(TEMPFOLDER))
        if(filesystem::file_time_type::clock::now()-entry.last_write_time() > 5min)
            filesystem::remove(entry);

}
