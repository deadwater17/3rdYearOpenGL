#pragma once
#ifndef MODEL_H
#define MODEL_H
#include <glm/glm.hpp>
#include <string>
#include <fstream>
#include <vector>
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <map>

#include "shader.h"

struct Model
{
    Model();
    // _mtlPath is optional: the path of the .mtl file, written the same way as the .obj path
    Model(const std::string& _path, const std::string& _mtlPath = "");

    Model(const Model& _copy);
    Model& operator=(const Model& _assign);
    virtual ~Model();

    GLsizei vertex_count() const;
    GLuint vao_id();

    void draw(Shader& shader);

    // The car is made of several materials (aluminium, grille, trim ...). A Part is the block
    // of triangles that use one material, so each block can be drawn with its own texture.
    struct Part
    {
        std::string name;         // material name from the .mtl, e.g. "aluminium"
        std::string diffuseMap;   // texture file named in the .mtl (map_Kd), "" if none
        glm::vec3 diffuse;        // diffuse colour from the .mtl (Kd)
        GLint first;              // first vertex of this block
        GLsizei count;            // how many vertices are in it
    };

    const std::vector<Part>& parts() const { return m_parts; }
    void drawPart(size_t _index);     // draws only one material's triangles

private:
    struct Vertex
    {
        Vertex();

        glm::vec3 position;
        glm::vec2 texcoord;
        glm::vec3 normal;
    };

    struct Face
    {
        Vertex a;
        Vertex b;
        Vertex c;
        int material = 0;     // which "usemtl" name this triangle uses
    };

    std::vector<Face> m_faces;
    std::vector<Part> m_parts;
    GLuint m_vaoid;
    GLuint m_vboid;
    bool m_dirty;

    // What one material in the .mtl file says
    struct MtlInfo
    {
        std::string map;                    // map_Kd texture file ("" = none)
        glm::vec3 kd = glm::vec3(0.8f);     // Kd diffuse colour
    };

    // THE MTL PARSER: reads one .mtl file and fills 'out' with name -> MtlInfo
    void loadMtl(const std::string& _path, std::map<std::string, MtlInfo>& _out);

    // Puts tokens[from] ... back together as one string (names can contain spaces)
    std::string join_tokens(const std::vector<std::string>& _tokens, size_t _from);

    void split_string_whitespace(const std::string& _input,
        std::vector<std::string>& _output);

    void split_string(const std::string& _input, char _splitter,
        std::vector<std::string>& _output);

};

#include <stdexcept>

inline Model::Model()
    : m_vboid(0)
    , m_vaoid(0)
    , m_dirty(false)
{
}

inline Model::Model(const std::string& _path, const std::string& _mtlPath)
    : m_vboid(0)
    , m_vaoid(0)
    , m_dirty(false)
{
    std::vector<glm::vec3> positions;
    std::vector<glm::vec2> tcs;
    std::vector<glm::vec3> normals;
    std::string currentline;

    std::ifstream file(_path.c_str());

    if (!file.is_open())
    {
        throw std::runtime_error("Failed to open model [" + _path + "]");
    }

    // OBJ indices are 1-based; negative ones count back from the end of the list.
    // Returns -1 for an empty field (e.g. the middle of "5//9"); throws for a genuinely bad index.
    auto resolve = [&](const std::string& s, size_t count) -> long
        {
            if (s.empty()) return -1;
            long i = atol(s.c_str());
            i = (i < 0) ? (long)count + i : i - 1;
            if (i < 0 || i >= (long)count)
            {
                throw std::runtime_error("OBJ face index out of range (" + s + ") in [" + _path + "]");
            }
            return i;
        };

    // Reads one "v", "v/vt", "v//vn" or "v/vt/vn" token into a vertex.
    auto parseVertex = [&](const std::string& token, Vertex& v)
        {
            std::vector<std::string> sub;
            split_string(token, '/', sub);

            long p = sub.size() >= 1 ? resolve(sub[0], positions.size()) : -1;
            long t = sub.size() >= 2 ? resolve(sub[1], tcs.size()) : -1;
            long n = sub.size() >= 3 ? resolve(sub[2], normals.size()) : -1;

            if (p >= 0) v.position = positions[p];
            v.texcoord = (t >= 0) ? tcs[t] : glm::vec2(0.0f);
            v.normal = (n >= 0) ? normals[n] : glm::vec3(0.0f);
        };

    // If the file has no normals, use the triangle's face normal so lighting still works.
    auto fillMissingNormals = [](Face& tri)
        {
            glm::vec3 n = glm::cross(tri.b.position - tri.a.position, tri.c.position - tri.a.position);
            float len = glm::length(n);
            if (len > 0.0f) n = n / len;

            Vertex* verts[3] = { &tri.a, &tri.b, &tri.c };
            for (Vertex* v : verts)
            {
                if (glm::dot(v->normal, v->normal) == 0.0f) v->normal = n;
            }
        };

    std::vector<std::string> matNames(1, "default");   // index 0 = triangles before any "usemtl"
    int currentMat = 0;                                // changes whenever a "usemtl" line is read

    while (std::getline(file, currentline))
    {
        if (currentline.length() < 1) continue;

        std::vector<std::string> tokens;
        split_string_whitespace(currentline, tokens);
        if (tokens.size() < 1) continue;

        if (tokens.at(0) == "v" && tokens.size() >= 4)
        {
            glm::vec3 p(atof(tokens.at(1).c_str()),
                atof(tokens.at(2).c_str()),
                atof(tokens.at(3).c_str()));

            positions.push_back(p);
        }
        else if (tokens.at(0) == "vt" && tokens.size() >= 3)
        {
            glm::vec2 tc(atof(tokens.at(1).c_str()),
                1.0f - atof(tokens.at(2).c_str()));

            tcs.push_back(tc);
        }
        else if (tokens.at(0) == "vn" && tokens.size() >= 4)
        {
            glm::vec3 n(atof(tokens.at(1).c_str()),
                atof(tokens.at(2).c_str()),
                atof(tokens.at(3).c_str()));

            normals.push_back(n);
        }
        else if (tokens.at(0) == "f" && tokens.size() >= 4)
        {
            Face f;
            parseVertex(tokens.at(1), f.a);

            for (size_t ti = 2; ti + 1 < tokens.size(); ti++)
            {
                parseVertex(tokens.at(ti), f.b);
                parseVertex(tokens.at(ti + 1), f.c);

                // work on a copy so a generated normal never leaks into the next triangle of the fan
                Face tri = f;
                tri.material = currentMat;       // remember which material this triangle uses
                fillMissingNormals(tri);

                m_faces.push_back(tri);
                m_dirty = true;
            }
        }
        else if (tokens.at(0) == "usemtl" && tokens.size() >= 2)
        {
            // "usemtl aluminium" - every face after this line uses that material.
            // Each name is stored once; triangles remember its position in matNames.
            std::string name = join_tokens(tokens, 1);
            std::vector<std::string>::iterator it = std::find(matNames.begin(), matNames.end(), name);
            currentMat = (int)(it - matNames.begin());
            if (it == matNames.end()) matNames.push_back(name);
        }
    }

    // ---- Materials ----
    // The .mtl path is whatever was passed in (empty = no material file)
    std::map<std::string, MtlInfo> library;            // material name -> its settings
    if (!_mtlPath.empty())
    {
        loadMtl(_mtlPath, library);
    }

    // Sort the triangles by material so each material is one unbroken block of vertices
    std::stable_sort(m_faces.begin(), m_faces.end(),
        [](const Face& a, const Face& b) { return a.material < b.material; });

    // Walk through the sorted triangles and record one Part per block
    size_t start = 0;
    while (start < m_faces.size())
    {
        int mat = m_faces[start].material;
        size_t end = start;
        while (end < m_faces.size() && m_faces[end].material == mat) ++end;

        Part part;
        part.name = matNames[mat];
        part.diffuse = glm::vec3(0.8f);
        part.first = (GLint)(start * 3);                  // 3 vertices per triangle
        part.count = (GLsizei)((end - start) * 3);

        std::map<std::string, MtlInfo>::const_iterator found = library.find(part.name);
        if (found != library.end())
        {
            part.diffuseMap = found->second.map;
            part.diffuse = found->second.kd;
        }

        m_parts.push_back(part);
        start = end;
    }
}

inline Model::~Model()
{
    if (m_vaoid)
    {
        glDeleteVertexArrays(1, &m_vaoid);
    }

    if (m_vboid)
    {
        glDeleteBuffers(1, &m_vboid);
    }
}

inline Model::Model(const Model& _copy)
    : m_vaoid(0)
    , m_vboid(0)
    , m_faces(_copy.m_faces)
    , m_parts(_copy.m_parts)
    , m_dirty(true)
{
}

inline Model& Model::operator=(const Model& _assign)
{
    m_faces = _assign.m_faces;
    m_parts = _assign.m_parts;
    m_dirty = true;

    return *this;
}

inline void Model::split_string_whitespace(const std::string& _input,
    std::vector<std::string>& _output)
{
    std::string curr;

    _output.clear();

    for (size_t i = 0; i < _input.length(); i++)
    {
        if (_input.at(i) == ' ' ||
            _input.at(i) == '\r' ||
            _input.at(i) == '\n' ||
            _input.at(i) == '\t')
        {
            if (curr.length() > 0)
            {
                _output.push_back(curr);
                curr = "";
            }
        }
        else
        {
            curr += _input.at(i);
        }
    }

    if (curr.length() > 0)
    {
        _output.push_back(curr);
    }
}

inline void Model::split_string(const std::string& _input, char _splitter,
    std::vector<std::string>& _output)
{
    std::string curr;

    _output.clear();

    for (size_t i = 0; i < _input.length(); i++)
    {
        if (_input.at(i) == _splitter)
        {
            _output.push_back(curr);
            curr = "";
        }
        else
        {
            curr += _input.at(i);
        }
    }

    if (curr.length() > 0)
    {
        _output.push_back(curr);
    }
}

inline GLuint Model::vao_id()
{
    if (!m_faces.size())
    {
        throw std::runtime_error("Model is empty");
    }

    if (!m_vboid)
    {
        glGenBuffers(1, &m_vboid);

        if (!m_vboid)
        {
            throw std::runtime_error("Failed to generate vertex buffer");
        }
    }

    if (!m_vaoid)
    {
        glGenVertexArrays(1, &m_vaoid);

        if (!m_vaoid)
        {
            throw std::runtime_error("Failed to generate vertex array");
        }
    }

    if (m_dirty)
    {
        std::vector<GLfloat> data;

        for (size_t fi = 0; fi < m_faces.size(); ++fi)
        {
            data.push_back(m_faces[fi].a.position.x);
            data.push_back(m_faces[fi].a.position.y);
            data.push_back(m_faces[fi].a.position.z);
            data.push_back(m_faces[fi].a.texcoord.x);
            data.push_back(m_faces[fi].a.texcoord.y);
            data.push_back(m_faces[fi].a.normal.x);
            data.push_back(m_faces[fi].a.normal.y);
            data.push_back(m_faces[fi].a.normal.z);

            data.push_back(m_faces[fi].b.position.x);
            data.push_back(m_faces[fi].b.position.y);
            data.push_back(m_faces[fi].b.position.z);
            data.push_back(m_faces[fi].b.texcoord.x);
            data.push_back(m_faces[fi].b.texcoord.y);
            data.push_back(m_faces[fi].b.normal.x);
            data.push_back(m_faces[fi].b.normal.y);
            data.push_back(m_faces[fi].b.normal.z);

            data.push_back(m_faces[fi].c.position.x);
            data.push_back(m_faces[fi].c.position.y);
            data.push_back(m_faces[fi].c.position.z);
            data.push_back(m_faces[fi].c.texcoord.x);
            data.push_back(m_faces[fi].c.texcoord.y);
            data.push_back(m_faces[fi].c.normal.x);
            data.push_back(m_faces[fi].c.normal.y);
            data.push_back(m_faces[fi].c.normal.z);
        }

        glBindBuffer(GL_ARRAY_BUFFER, m_vboid);
        glBufferData(GL_ARRAY_BUFFER, data.size() * sizeof(data.at(0)), &data.at(0), GL_STATIC_DRAW);
        glBindBuffer(GL_ARRAY_BUFFER, 0);

        glBindVertexArray(m_vaoid);
        glBindBuffer(GL_ARRAY_BUFFER, m_vboid);

        // Layout matches default.vert: 0 = position, 1 = normal, 3 = texture coordinates.
        // Location 2 is the colour attribute, which OBJ models don't have, so it stays disabled.
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE,
            8 * sizeof(GLfloat), (void*)0);
        glEnableVertexAttribArray(0);

        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE,
            8 * sizeof(GLfloat), (void*)(5 * sizeof(GLfloat)));
        glEnableVertexAttribArray(1);

        glVertexAttribPointer(3, 2, GL_FLOAT, GL_FALSE,
            8 * sizeof(GLfloat), (void*)(3 * sizeof(GLfloat)));
        glEnableVertexAttribArray(3);

        glBindVertexArray(0);
        glBindBuffer(GL_ARRAY_BUFFER, 0);

        m_dirty = false;
    }

    return m_vaoid;
}

inline GLsizei Model::vertex_count() const
{
    return (GLsizei)m_faces.size() * 3;
}

inline Model::Vertex::Vertex()
    : position(0, 0, 0)
    , texcoord(0, 0)
    , normal(0, 0, 0)
{
}


inline void Model::draw(Shader& shader)
{
    shader.Activate();
    glBindVertexArray(vao_id());     // vao_id() creates and uploads the buffers on first use
    glDrawArrays(GL_TRIANGLES, 0, vertex_count());
    glBindVertexArray(0);
}

// Reads a .mtl file. The lines we care about look like this:
//
//   newmtl aluminium            <- starts a material called "aluminium"
//   Kd 0.8 0.8 0.8              <- its diffuse colour (red green blue, 0 to 1)
//   map_Kd aluminium.png        <- the texture file for its colour (optional)
//
// Every line after a "newmtl" belongs to that material until the next "newmtl".
inline void Model::loadMtl(const std::string& _path, std::map<std::string, MtlInfo>& _out)
{
    std::ifstream file(_path.c_str());

    if (!file.is_open())
    {
        throw std::runtime_error("Failed to open material file [" + _path + "]");
    }

    std::string line;
    MtlInfo* current = nullptr;           // the material the following lines belong to

    while (std::getline(file, line))
    {
        std::vector<std::string> tokens;
        split_string_whitespace(line, tokens);
        if (tokens.size() < 2) continue;

        if (tokens.at(0) == "newmtl")
        {
            current = &_out[join_tokens(tokens, 1)];
            current->map.clear();
            current->kd = glm::vec3(0.8f);
        }
        else if (current && tokens.at(0) == "Kd" && tokens.size() >= 4)
        {
            current->kd = glm::vec3(atof(tokens.at(1).c_str()),
                atof(tokens.at(2).c_str()),
                atof(tokens.at(3).c_str()));
        }
        else if (current && tokens.at(0) == "map_Kd")
        {
            // Options such as "-s 1 1 1" can come first; the file name is always last
            current->map = tokens.back();
        }
    }
}

inline std::string Model::join_tokens(const std::vector<std::string>& _tokens, size_t _from)
{
    std::string result;

    for (size_t i = _from; i < _tokens.size(); i++)
    {
        if (i > _from) result += ' ';
        result += _tokens.at(i);
    }

    return result;
}

// Draws one material's block of triangles (the caller binds that material's texture first)
inline void Model::drawPart(size_t _index)
{
    const Part& part = m_parts.at(_index);

    glBindVertexArray(vao_id());
    glDrawArrays(GL_TRIANGLES, part.first, part.count);
    glBindVertexArray(0);
}

#endif