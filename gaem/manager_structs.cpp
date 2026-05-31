class TextureManager
{
    vector<Texture> textures;
    unordered_map<string, u8> textureNameToID;

public:
    Texture* getTexture(u8 ID)
    {
        return &textures[ID];
    }

    u8 LoadTexture(const string& fullPath, const string& name) {
        if (textureNameToID.find(name) != textureNameToID.end())
            return textureNameToID[name];

        Texture t;
        int w, h, ch;
        unsigned char* img = stbi_load(fullPath.c_str(), &w, &h, &ch, 0);
        if (!img) throw std::runtime_error("Failed to load texture: " + fullPath);

        t.width = w;
        t.height = h;
        t.channel = ch;
        t.img.resize(w * h);
        for (int i = 0; i < w * h; ++i) {
            uint8_t r = img[i * ch + 0];
            uint8_t g = ch >= 3 ? img[i * ch + 1] : r;
            uint8_t b = ch >= 3 ? img[i * ch + 2] : r;
            t.img[i] = (r << 16) | (g << 8) | b;
        }
        stbi_image_free(img);

        u8 texID = (u8)textures.size();
        textures.push_back(std::move(t));
        textureNameToID[name] = texID;
        return texID;
    }

    u8 getTextureID(string name)
    {
        return (textureNameToID.find(name) != textureNameToID.end()) ? textureNameToID[name] : 255;
    }
};

class MeshManager
{
    vector<Mesh> meshes;
public:
    Mesh& getMesh(u8 id) { return meshes[id]; }

    u8 LoadMesh(const std::string& objPath, bool hasTexture, TextureManager& textureManager)
    {
        std::ifstream f(objPath);
        if (!f.is_open())
            return 255; // error: invalid mesh ID

        std::vector<vec3d> verts;
        std::vector<vec2d> texs;
        Mesh t_mesh;

        std::string currentMaterial;
        u8 currentTexID = 255; // 255 = invalid

        while (!f.eof())
        {
            char line[128];
            f.getline(line, 128);
            if (line[0] == '\0') continue;

            std::strstream s;
            s << line;

            char junk;

            if (line[0] == 'v')
            {
                if (line[1] == 't')
                {
                    vec2d v;
                    s >> junk >> junk >> v.u >> v.v;
                    v.v = 1.0f - v.v; // flip v
                    texs.push_back(v);
                }
                else
                {
                    vec3d v;
                    s >> junk >> v.x >> v.y >> v.z;
                    verts.push_back(v);
                }
            }
            else if (hasTexture && line[0] == 'u')
            {
                std::string materialName;
                s >> materialName >> materialName; // skip "usemtl"
                currentMaterial = materialName;
                currentTexID = textureManager.getTextureID(currentMaterial);
                //DebugLog("loaded boss");
            }
            else if (line[0] == 'f')
            {
                if (!hasTexture)
                {
                    int fIdx[3];
                    s >> junk >> fIdx[0] >> fIdx[1] >> fIdx[2];
                    t_mesh.tris.push_back({
                        verts[fIdx[0] - 1],
                        verts[fIdx[1] - 1],
                        verts[fIdx[2] - 1],
                        /* no tex coords, no texID */
                        });
                }
                else
                {
                    s >> junk;
                    std::string tokens[6];
                    int nTokenCount = -1;

                    while (!s.eof())
                    {
                        char c = s.get();
                        if (c == ' ' || c == '/')
                            nTokenCount++;
                        else
                            tokens[nTokenCount].append(1, c);
                    }
                    if (!tokens[nTokenCount].empty())
                        tokens[nTokenCount].pop_back();

                    triangle tri = {
                        verts[stoi(tokens[0]) - 1],
                        verts[stoi(tokens[2]) - 1],
                        verts[stoi(tokens[4]) - 1],
                        texs[stoi(tokens[1]) - 1],
                        texs[stoi(tokens[3]) - 1],
                        texs[stoi(tokens[5]) - 1],currentTexID
                    };
                    t_mesh.tris.push_back(tri);
                }
            }
        }

        meshes.push_back(std::move(t_mesh));
        return (u8)(meshes.size() - 1);
    }
};

internal void
render_body(Body b, mat4x4& matWorld, mat4x4& matView, MeshManager* meshManager, TextureManager* textureManager);


class BodyManager
{
    vector<Body> bodies;

public:
    bool CreateBody(string name, u8 meshID)
    {
        bodies.emplace_back(name, meshID);
        return true;
    }
    void render_all(mat4x4& matWorld, mat4x4& matView, MeshManager* meshManager, TextureManager* textureManager)
    {
        for (Body b : bodies)
            render_body(b, matWorld, matView, meshManager, textureManager);
    }
};


BodyManager bodyManager = BodyManager();
TextureManager textureManager = TextureManager();
MeshManager meshManager = MeshManager();