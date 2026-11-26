#include <iostream>
#include <string>
#include <fstream>
#include <sstream>
#include <vector>
#include "modelReader.hpp"

using namespace std;

namespace {

void parseFaceToken(const string& token, unsigned int& vIdx, unsigned int& vtIdx, unsigned int& vnIdx) {
    istringstream tokenStream(token);
    string part;

    vIdx = 0;
    vtIdx = 0;
    vnIdx = 0;

    if (getline(tokenStream, part, '/') && !part.empty()) {
        vIdx = stoul(part) - 1;
    }
    if (getline(tokenStream, part, '/') && !part.empty()) {
        vtIdx = stoul(part) - 1;
    }
    if (getline(tokenStream, part, '/') && !part.empty()) {
        vnIdx = stoul(part) - 1;
    }
}
}

void modelReader_readFile(const string& filename, objData& obj){
    string line, prefix;
    ifstream file(filename);
    std::istringstream stream(line);
    float x,y,z;

    if(!file.is_open()){
        cerr << "Error at opening file:" <<filename <<endl;
        return;
    }
    while(!file.eof()){
        getline(file,line);
        istringstream stream(line);

        if(!(stream>>prefix)){
            continue; //empty line
        }
        //check which kind of info are we reading
        if (prefix == "v"){ //vertex
            
            stream>>x>>y>>z;
                
            obj.vertices.push_back(x);
            obj.vertices.push_back(y);
            obj.vertices.push_back(z);

        }
        else if (prefix == "vn"){ //vertex normal
            stream>>x>>y>>z;
            obj.vertexNormals.push_back(x);
            obj.vertexNormals.push_back(y);
            obj.vertexNormals.push_back(z);
        }
        else if(prefix == "vt"){ // texture coordinates
            stream>>x>>y>>z;
            obj.vertexTexCord.push_back(x);
            obj.vertexTexCord.push_back(y);
            obj.vertexTexCord.push_back(z);
        }
        else if (prefix == "f") { // faces (e.g., 69/53/31 65/48/22 44/55/33)
            vector<string> tokens;
            string token;
            while (stream >> token) {
                tokens.push_back(token);
            }

            if (tokens.size() >= 3) {
                vector<unsigned int> faceV;
                faceV.reserve(tokens.size());

                for (const string& t : tokens) {
                    unsigned int vIdx = 0, vtIdx = 0, vnIdx = 0;
                    parseFaceToken(t, vIdx, vtIdx, vnIdx);
                    faceV.push_back(vIdx);
                }

                // Triangulación en abanico (soporta triángulos, quads y polígonos)
                for (size_t i = 1; i + 1 < faceV.size(); ++i) {
                    obj.faceIndices.push_back(faceV[0]);
                    obj.faceIndices.push_back(faceV[i]);
                    obj.faceIndices.push_back(faceV[i + 1]);
                }
            }
        }
    }
    file.close();
}