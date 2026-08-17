class TextureManager
{
    vector<Texture> textures;
    unordered_map<string, u8> textureNameToID;

public:
    Texture* getTexture(u8 ID)
    {
        if (ID >= textures.size()) return nullptr;
        return &textures[ID];
    }

    u8 LoadTexture(const string& path) {
        if (textureNameToID.find(path) != textureNameToID.end())
            return textureNameToID[path];

        int w, h, ch;
        unsigned char* img = stbi_load(path.c_str(), &w, &h, &ch, 0);
        if (!img) {
            DebugLog("LoadTexture failed: " + path);
            return 255;
        }

        Texture t;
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
        textureNameToID[path] = texID;
        return texID;
    }

};

class MeshManager
{
    vector<Mesh> meshes;
    unordered_map<string, u8> meshNameToID;
public:
    Mesh* getMesh(u8 id)
    {
        if (id >= meshes.size()) return nullptr;
        return &meshes[id];
    }

    u8 LoadMesh(const string& name, TextureManager& textureManager)
    {
        if (meshNameToID.find(name) != meshNameToID.end())
            return meshNameToID[name];

        string folder  = "assets/models/" + name + "/";
        string objPath = folder + name + ".obj";

        tinyobj::attrib_t                attrib;
        vector<tinyobj::shape_t>         shapes;
        vector<tinyobj::material_t>      materials;
        string warn, err;

        bool ok = tinyobj::LoadObj(&attrib, &shapes, &materials,
                                   &warn, &err,
                                   objPath.c_str(),
                                   folder.c_str(),
                                   true);
        if (!warn.empty()) DebugLog("LoadMesh warn (" + name + "): " + warn);
        if (!ok) {
            DebugLog("LoadMesh tinyobj failed for " + name + ": " + err);
            return 255;
        }

        vector<u8> matToTex(materials.size(), 255);
        for (size_t i = 0; i < materials.size(); ++i)
        {
            const string& tex = materials[i].diffuse_texname;
            if (tex.empty()) continue;
            string p = folder + tex;
            if (!filesystem::exists(p))
                p = folder + "textures/" + tex;
            matToTex[i] = textureManager.LoadTexture(p);
        }

        Mesh mesh;
        for (const auto& shape : shapes)
        {
            size_t idx = 0;
            for (size_t f = 0; f < shape.mesh.num_face_vertices.size(); ++f)
            {
                triangle tri;
                int matID = shape.mesh.material_ids[f];
                tri.texID = (matID >= 0 && matID < (int)matToTex.size())
                          ? matToTex[matID] : 255;

                for (int v = 0; v < 3; ++v)
                {
                    const auto& ix = shape.mesh.indices[idx + v];
                    tri.p[v] = { attrib.vertices[3 * ix.vertex_index + 0],
                                 attrib.vertices[3 * ix.vertex_index + 1],
                                 attrib.vertices[3 * ix.vertex_index + 2] };
                    if (ix.texcoord_index >= 0)
                    {
                        float u  = attrib.texcoords[2 * ix.texcoord_index + 0];
                        float vt = attrib.texcoords[2 * ix.texcoord_index + 1];
                        tri.t[v] = { u, 1.0f - vt };
                    }
                }
                mesh.tris.push_back(tri);
                idx += 3;
            }
        }

        meshes.push_back(std::move(mesh));
        u8 meshID = (u8)(meshes.size() - 1);
        meshNameToID[name] = meshID;
        return meshID;
    }
};

internal void
render_body(Body& b, mat4x4& matView, MeshManager* meshManager, TextureManager* textureManager);


class BodyManager
{
    vector<Body> bodies;

public:
    u8 CreateBody(string name, u8 meshID, vec3d pos = { 0,0,0 }, vec3d rot = { 0,0,0 }, vec3d scale = { 1,1,1 })
    {
        bodies.emplace_back(name, meshID, pos, rot, scale);
        return (u8)(bodies.size() - 1);
    }

    Body* getBody(u8 id)
    {
        if (id >= bodies.size()) return nullptr;
        return &bodies[id];
    }

    void render_all(mat4x4& matView, MeshManager* meshManager, TextureManager* textureManager)
    {
        for (Body& b : bodies)
            render_body(b, matView, meshManager, textureManager);
    }
};


BodyManager bodyManager = BodyManager();
TextureManager textureManager = TextureManager();
MeshManager meshManager = MeshManager();
