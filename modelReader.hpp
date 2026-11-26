#ifndef MODEL_READER_HPP
#define MODEL_READER_HPP

#include <string>
#include <vector>

struct objData{
    std::vector <float> vertices;
    std::vector <float> vertexNormals;
    std::vector <float> vertexTexCord;
    std::vector <unsigned int> faceIndices;
};

void modelReader_readFile(const std::string& filename, objData& obj);
void printVertices(const objData& obj);

#endif