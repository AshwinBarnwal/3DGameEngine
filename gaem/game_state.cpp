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


struct BodySpec
{
    string name;
    vec3d pos   = { 0,0,0 };
    vec3d rot   = { 0,0,0 };
    vec3d scale = { 1,1,1 };
};

internal bool LoadBody(const BodySpec& spec, TextureManager& textureManager, MeshManager& meshManager, BodyManager& bodyManager)
{
    u8 meshID = meshManager.LoadMesh(spec.name, textureManager);
    if (meshID == 255) {
        DebugLog("LoadBody: failed to load mesh for " + spec.name);
        return false;
    }
    bodyManager.CreateBody(spec.name, meshID, spec.pos, spec.rot, spec.scale);
    return true;
}



vector<BodySpec> bodyList = {
    { "cottage", { 0,  0, 3 } },
    { "cottage", { 40, 0, 3 }, { 0, 1.0f, 0 } },
};

internal bool
initialize_game()
{
    pDepthBuffer = new float[render_state.width * render_state.height];
    matProj = projection(90.0f, (float)render_state.height / (float)render_state.width, 0.1f, 1000.0f);

    /*
    Legacy direct STB texture-loading experiment. TextureManager now owns this
    conversion and lifetime management.
    img = stbi_load("assets/models/cottage/textures/cottage_diffuse.png",
                    &tex.width, &tex.height, &tex.channel, 0);
    if (!img) return false;
    tex.img.resize(tex.width * tex.height);
    for (int i = 0; i < tex.width * tex.height; ++i) {
        uint8_t r = img[i * tex.channel + 0];
        uint8_t g = tex.channel >= 3 ? img[i * tex.channel + 1] : r;
        uint8_t b = tex.channel >= 3 ? img[i * tex.channel + 2] : r;
        tex.img[i] = (r << 16) | (g << 8) | b;
    }
    stbi_image_free(img);
    */

    /*
    meshCube.tris = {
        // SOUTH
        triangle(vec3d(0.0f, 0.0f, 0.0f), vec3d(0.0f, 1.0f, 0.0f), vec3d(1.0f, 1.0f, 0.0f), vec2d(0.0f, 1.0f), vec2d(0.0f, 0.0f), vec2d(1.0f, 0.0f)),
        triangle(vec3d(0.0f, 0.0f, 0.0f), vec3d(1.0f, 1.0f, 0.0f), vec3d(1.0f, 0.0f, 0.0f), vec2d(0.0f, 1.0f), vec2d(1.0f, 0.0f), vec2d(1.0f, 1.0f)),
        // EAST
        triangle(vec3d(1.0f, 0.0f, 0.0f), vec3d(1.0f, 1.0f, 0.0f), vec3d(1.0f, 1.0f, 1.0f), vec2d(0.0f, 1.0f), vec2d(0.0f, 0.0f), vec2d(1.0f, 0.0f)),
        triangle(vec3d(1.0f, 0.0f, 0.0f), vec3d(1.0f, 1.0f, 1.0f), vec3d(1.0f, 0.0f, 1.0f), vec2d(0.0f, 1.0f), vec2d(1.0f, 0.0f), vec2d(1.0f, 1.0f)),
        // NORTH
        triangle(vec3d(1.0f, 0.0f, 1.0f), vec3d(1.0f, 1.0f, 1.0f), vec3d(0.0f, 1.0f, 1.0f), vec2d(0.0f, 1.0f), vec2d(0.0f, 0.0f), vec2d(1.0f, 0.0f)),
        triangle(vec3d(1.0f, 0.0f, 1.0f), vec3d(0.0f, 1.0f, 1.0f), vec3d(0.0f, 0.0f, 1.0f), vec2d(0.0f, 1.0f), vec2d(1.0f, 0.0f), vec2d(1.0f, 1.0f)),
        // WEST
        triangle(vec3d(0.0f, 0.0f, 1.0f), vec3d(0.0f, 1.0f, 1.0f), vec3d(0.0f, 1.0f, 0.0f), vec2d(0.0f, 1.0f), vec2d(0.0f, 0.0f), vec2d(1.0f, 0.0f)),
        triangle(vec3d(0.0f, 0.0f, 1.0f), vec3d(0.0f, 1.0f, 0.0f), vec3d(0.0f, 0.0f, 0.0f), vec2d(0.0f, 1.0f), vec2d(1.0f, 0.0f), vec2d(1.0f, 1.0f)),
        // TOP
        triangle(vec3d(0.0f, 1.0f, 0.0f), vec3d(0.0f, 1.0f, 1.0f), vec3d(1.0f, 1.0f, 1.0f), vec2d(0.0f, 1.0f), vec2d(0.0f, 0.0f), vec2d(1.0f, 0.0f)),
        triangle(vec3d(0.0f, 1.0f, 0.0f), vec3d(1.0f, 1.0f, 1.0f), vec3d(1.0f, 1.0f, 0.0f), vec2d(0.0f, 1.0f), vec2d(1.0f, 0.0f), vec2d(1.0f, 1.0f)),
        // BOTTOM
        triangle(vec3d(1.0f, 0.0f, 1.0f), vec3d(0.0f, 0.0f, 1.0f), vec3d(0.0f, 0.0f, 0.0f), vec2d(0.0f, 1.0f), vec2d(0.0f, 0.0f), vec2d(1.0f, 0.0f)),
        triangle(vec3d(1.0f, 0.0f, 1.0f), vec3d(0.0f, 0.0f, 0.0f), vec3d(1.0f, 0.0f, 0.0f), vec2d(0.0f, 1.0f), vec2d(1.0f, 0.0f), vec2d(1.0f, 1.0f)),
    };
    */

    for (const BodySpec& spec : bodyList)
        if (!LoadBody(spec, textureManager, meshManager, bodyManager))
            return false;

    return true;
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

	vec3d vForward = vLookDir * (8.0f * dt);

	if (is_down(BUTTON_W)) vCamera = vCamera + vForward;
	if (is_down(BUTTON_S)) vCamera = vCamera - vForward;
	
	if (is_down(BUTTON_A)) fYaw += 2.0f * dt;
	if (is_down(BUTTON_D)) fYaw -= 2.0f * dt;
    fYaw -= 0.01f *(input->cursor_pos.x - cursor_origin.x);
    fPitch += 0.01f * (input->cursor_pos.y - cursor_origin.y);
    fPitch = std::clamp(fPitch, -1.5f, 1.5f);

	vec3d vUp = { 0, 1, 0 };
	vec3d vTarget = { 0, 0, 1 };
    mat4x4 matPitch = rotationX(fPitch);
    mat4x4 matYaw = rotationY(fYaw);
    mat4x4 matCameraRot = matPitch * matYaw;
	vLookDir = matCameraRot * vTarget;
	vTarget = vCamera + vLookDir;

	mat4x4 matCamera = pointAt(vCamera, vTarget, vUp);

    mat4x4 matView = quickInverse(matCamera);

    // Clear once per frame so depth comparisons remain valid across all bodies.
    for (int i = 0; i < render_state.width * render_state.height; ++i)
        pDepthBuffer[i] = 0.0f;

    bodyManager.render_all(matView, &meshManager, &textureManager);
}
