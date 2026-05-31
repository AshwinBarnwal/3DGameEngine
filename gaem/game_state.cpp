struct GameState {
    vec3d vCamera;
    vec3d vLookDir;
    float fYaw;
    float fPitch;
    float fTheta;
    float cursorx;
    float cursory;
};

struct RenderContext {

};


internal bool bLoadMTL(const string name, TextureManager& textureManager)
{
    string mtlFile = "assets/models/" + name + "/" + name + ".mtl";
    if (!filesystem::exists(mtlFile))
        return false;

    ifstream f(mtlFile);
    if (!f.is_open())
        return false;

    string line;
    string currentTex;

    while (getline(f, line))
    {
        if (line.empty() || line[0] == '#')
            continue;

        // trim leading spaces
        size_t first = line.find_first_not_of(" \t");
        if (first == string::npos) continue;
        line = line.substr(first);

        if (line.rfind("newmtl", 0) == 0)  // starts with "newmtl"
        {
            // e.g. "newmtl material0"
            istringstream ss(line);
            string tag; ss >> tag >> currentTex;
        }
        else if (line.rfind("map_Kd", 0) == 0) // starts with "map_Kd"
        {
            // e.g. "map_Kd texture.png"
            istringstream ss(line);
            string tag, texFile;
            ss >> tag >> texFile;

            string texPath = "assets/models/" + name + "/" + texFile;
            if (filesystem::exists(texPath))
            {
                textureManager.LoadTexture(currentTex, texPath);
            }
            else
            {
                DebugLog("bLoadMTL: texture file not found: " + texPath);
            }
        }
    }
    return true;
}

u8 uLoadOBJ(const string name, MeshManager& meshManager, TextureManager& textureManager, bool bHasTexture = false )
{
    string objPath = "assets/models/" + name + "/" + name + ".obj";
    if (!filesystem::exists(objPath)) return 255;

    return meshManager.LoadMesh(objPath, bHasTexture, textureManager);
}

internal bool LoadBody(string name, TextureManager& textureManager, MeshManager& meshManager, BodyManager& bodyManager)
{
    string basePath = "assets/models/" + name + "/";
    string objFile = basePath + name + ".obj";
    string mtlFile = basePath + name + ".mtl";

    u8 meshID = uLoadOBJ(name, meshManager, textureManager, (filesystem::exists(mtlFile)) ? bLoadMTL(name, textureManager) : false);
    if (meshID == 255) {
        DebugLog("LoadBody: failed to load mesh for " + name);
        return false;
    }
    return bodyManager.CreateBody(name, meshID);
}



vector<string> bodyList = {"cottage"};

internal bool
initialize_game()
{
    pDepthBuffer = new float[render_state.width * render_state.height];
    matProj = Matrix_MakeProjection(90.0f, (float)render_state.height / (float)render_state.width, 0.1f, 1000.0f);
    
    for (string i : bodyList)
        if (!LoadBody(i, textureManager, meshManager, bodyManager))
            return false;

    return true;
    /*
    //img = stbi_load("assets/models/cottage/textures/cottage_diffuse.png", &tex.width, &tex.height, &tex.channel, 0);
    //if (!img) return false;
    //DebugLog("Channel count " + to_string(tex.channel));
    //tex.img.resize(tex.width * tex.height);

    //for (int i = 0; i < tex.width * tex.height; ++i) {
    //    uint8_t r, g, b;

    //    if (tex.channel >= 3) {
    //        r = img[i * tex.channel + 0];
    //        g = img[i * tex.channel + 1];
    //        b = img[i * tex.channel + 2];
    //    }
    //    else if (tex.channel == 1) {
    //        r = g = b = img[i]; // grayscale
    //    }
    //    else {
    //        r = g = b = 0;
    //    }

    //    tex.img[i] = (r << 16) | (g << 8) | b; // 0x00RRGGBB
    //}
    //stbi_image_free(img);
    //return meshCube.LoadFromObjectFile("assets/models/cottage/cottage.obj", true);
    //meshCube.tris = {

    //    // SOUTH
    //    triangle(vec3d(0.0f, 0.0f, 0.0f),    vec3d(0.0f, 1.0f, 0.0f),    vec3d(1.0f, 1.0f, 0.0f) , vec2d(0.0f, 1.0f), vec2d(0.0f, 0.0f), vec2d(1.0f, 0.0f)),
    //    triangle(vec3d(0.0f, 0.0f, 0.0f),    vec3d(1.0f, 1.0f, 0.0f),    vec3d(1.0f, 0.0f, 0.0f) , vec2d(0.0f, 1.0f), vec2d(1.0f, 0.0f), vec2d(1.0f, 1.0f)),

    //    // EAST                                                      
    //    triangle(vec3d(1.0f, 0.0f, 0.0f),    vec3d(1.0f, 1.0f, 0.0f),    vec3d(1.0f, 1.0f, 1.0f) , vec2d(0.0f, 1.0f), vec2d(0.0f, 0.0f), vec2d(1.0f, 0.0f)),
    //    triangle(vec3d(1.0f, 0.0f, 0.0f),    vec3d(1.0f, 1.0f, 1.0f),    vec3d(1.0f, 0.0f, 1.0f) , vec2d(0.0f, 1.0f), vec2d(1.0f, 0.0f), vec2d(1.0f, 1.0f)),

    //    // NORTH                                                     
    //    triangle(vec3d(1.0f, 0.0f, 1.0f),    vec3d(1.0f, 1.0f, 1.0f),    vec3d(0.0f, 1.0f, 1.0f) , vec2d(0.0f, 1.0f), vec2d(0.0f, 0.0f), vec2d(1.0f, 0.0f)),
    //    triangle(vec3d(1.0f, 0.0f, 1.0f),    vec3d(0.0f, 1.0f, 1.0f),    vec3d(0.0f, 0.0f, 1.0f) , vec2d(0.0f, 1.0f), vec2d(1.0f, 0.0f), vec2d(1.0f, 1.0f)),

    //    // WEST                                                      
    //    triangle(vec3d(0.0f, 0.0f, 1.0f),    vec3d(0.0f, 1.0f, 1.0f),    vec3d(0.0f, 1.0f, 0.0f) ,vec2d(0.0f, 1.0f), vec2d(0.0f, 0.0f), vec2d(1.0f, 0.0f)),
    //    triangle(vec3d(0.0f, 0.0f, 1.0f),    vec3d(0.0f, 1.0f, 0.0f),    vec3d(0.0f, 0.0f, 0.0f) , vec2d(0.0f, 1.0f), vec2d(1.0f, 0.0f), vec2d(1.0f, 1.0f)),

    //    // TOP                                                       
    //    triangle(vec3d(0.0f, 1.0f, 0.0f),    vec3d(0.0f, 1.0f, 1.0f),    vec3d(1.0f, 1.0f, 1.0f) , vec2d(0.0f, 1.0f), vec2d(0.0f, 0.0f), vec2d(1.0f, 0.0f)),
    //    triangle(vec3d(0.0f, 1.0f, 0.0f),    vec3d(1.0f, 1.0f, 1.0f),    vec3d(1.0f, 1.0f, 0.0f) , vec2d(0.0f, 1.0f), vec2d(1.0f, 0.0f), vec2d(1.0f, 1.0f)),

    //    // BOTTOM                                                    
    //    triangle(vec3d(1.0f, 0.0f, 1.0f),    vec3d(0.0f, 0.0f, 1.0f),    vec3d(0.0f, 0.0f, 0.0f) , vec2d(0.0f, 1.0f), vec2d(0.0f, 0.0f), vec2d(1.0f, 0.0f)),
    //    triangle(vec3d(1.0f, 0.0f, 1.0f),    vec3d(0.0f, 0.0f, 0.0f),    vec3d(1.0f, 0.0f, 0.0f) , vec2d(0.0f, 1.0f), vec2d(1.0f, 0.0f), vec2d(1.0f, 1.0f)),

    //};
    //return true;
    */
}


void simulate_game(Input* input, float dt)
{
    clear_screen(0x000000);
    //draw_image(tex);
	cursorx += 0.1 * (input->cursor_pos.x - cursor_origin.x);
	cursory -= 0.1*(input->cursor_pos.y-cursor_origin.y);
	if (is_down(BUTTON_UP)) vCamera.y += 8.0f * dt;
	if (is_down(BUTTON_DOWN)) vCamera.y -= 8.0f * dt;
	if (is_down(BUTTON_LEFT)) vCamera.x += 8.0f * dt;
	if (is_down(BUTTON_RIGHT)) vCamera.x -= 8.0f * dt;

	vec3d vForward = Vector_Mul(vLookDir, 8.0f * dt);

	if (is_down(BUTTON_W)) vCamera = Vector_Add(vCamera, vForward);
	if (is_down(BUTTON_S)) vCamera = Vector_Sub(vCamera, vForward);
	
	if (is_down(BUTTON_A)) fYaw += 2.0f * dt;
	if (is_down(BUTTON_D)) fYaw -= 2.0f * dt;
    fYaw -= 0.01f *(input->cursor_pos.x - cursor_origin.x);
    fPitch += 0.01f * (input->cursor_pos.y - cursor_origin.y);
    fPitch = std::clamp(fPitch, -1.5f, 1.5f);
	mat4x4 matRotZ, matRotX;
	//fTheta += 1.0f * dt;

	matRotZ = Matrix_MakeRotationZ(fTheta * 0.5f);
	matRotX = Matrix_MakeRotationX(fTheta);

	mat4x4 matTrans;
	matTrans = Matrix_MakeTranslation(0.0f, 0.0f, 3.0f);

	mat4x4 matWorld;
	matWorld = Matrix_MakeIdentity();	// Form World Matrix
	matWorld = Matrix_MultiplyMatrix(matRotZ, matRotX); // Transform by rotation
	matWorld = Matrix_MultiplyMatrix(matWorld, matTrans); // Transform by translation


	//vLookDir = { 0, 0, 1 };
	vec3d vUp = { 0, 1, 0 };
	vec3d vTarget = { 0, 0, 1 };
    mat4x4 matPitch = Matrix_MakeRotationX(fPitch);
    mat4x4 matYaw = Matrix_MakeRotationY(fYaw);
    mat4x4 matCameraRot = Matrix_MultiplyMatrix(matPitch, matYaw);
	vLookDir = Matrix_MultiplyVector(matCameraRot, vTarget);
	vTarget = Vector_Add(vCamera, vLookDir);

	mat4x4 matCamera = Matrix_PointAt(vCamera, vTarget, vUp);

	mat4x4 matView = Matrix_QuickInverse(matCamera);

    bodyManager.render_all(matWorld, matView, &meshManager, &textureManager);
}