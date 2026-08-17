#define is_down(b) input->buttons[b].is_down
#define pressed(b) (input->buttons[b].is_down && input->buttons[b].changed)
#define released(b) (!input->buttons[b].is_down && input->buttons[b].changed)

float cursorx=0, cursory=0;

/*
float player_1_p, player_1_dp, player_2_p, player_2_dp;
float arena_half_size_x=85, arena_half_size_y=45;
float player_half_size_x = 2.5, player_half_size_y = 12;
float ball_speed=150,ball_p_x, ball_p_y, ball_dp_x=ball_speed, ball_dp_y;

mesh meshCube;
*/

mat4x4 matProj;
vec3d vCamera;
vec3d vLookDir;
float fYaw;
float fPitch;

/*
Legacy single-mesh animation and direct texture-loading experiment. The active
path now stores transforms on Body and loads textures through TextureManager.
float fTheta;
Texture tex;
unsigned char* img;
*/

Light gLights[] = {
    { normalize({  0.0f,  0.0f, -1.0f }), 1.0f },
    { normalize({ 0.0f, 1.0f, 1.0f }), 0.2f },
    { normalize({  -1.0f,  0.0f, -1.0f }), 0.3f }
};

/*
internal void
simulate_player(float* p, float* dp, float ddp, float dt) {
	ddp -= *dp * 10.f;
	*p = *p + (*dp) * dt + ddp * dt * dt * 0.5f;
	*dp = *dp + ddp * dt;

	if (*p + player_half_size_y > arena_half_size_y) {
		*p = arena_half_size_y - player_half_size_y;
		*dp = 0;
	}
	if (*p - player_half_size_y < -arena_half_size_y) {
		*p = -arena_half_size_y + player_half_size_y;
		*dp = 0;
	}
}
*/

internal void
render_body(Body& b, mat4x4& matView, MeshManager* meshManager, TextureManager* textureManager) {
    Mesh* mesh = meshManager->getMesh(b.meshID);
    if (!mesh) return;

    mat4x4 matWorld = scale(b.scale) * rotation(b.rot) * translation(b.pos);

    vector<triangle> vecTrianglesToRaster;
    
#pragma omp parallel
    {
        vector<triangle> localList;

#pragma omp for schedule(dynamic)
        for (int i = 0; i < (int)mesh->tris.size(); ++i)
        {
            const triangle& tri = mesh->tris[i];

            triangle triProjected{}, triTransformed{}, triViewed{};

            triTransformed.p[0] = matWorld * tri.p[0];
            triTransformed.p[1] = matWorld * tri.p[1];
            triTransformed.p[2] = matWorld * tri.p[2];
            triTransformed.base  = tri.base;
            triTransformed.texID = tri.texID;
            triTransformed.t[0] = tri.t[0];
            triTransformed.t[1] = tri.t[1];
            triTransformed.t[2] = tri.t[2];

            vec3d line1 = triTransformed.p[1] - triTransformed.p[0];
            vec3d line2 = triTransformed.p[2] - triTransformed.p[0];
            vec3d normal = normalize(cross(line1, line2));
            vec3d vCameraRay = triTransformed.p[0] - vCamera;

            if (dot(normal, vCameraRay) < 0.0f)
            {
                float totalLum = 0.0f;
                for (int i=0;i<3;i++)
                {
                    float dp = max(0.0f, dot(normal, gLights[i].dir));
                    totalLum += dp * gLights[i].intensity;
                }
                totalLum = max(0.15f, totalLum);
                triTransformed.col = get_color(triTransformed, totalLum);
                triTransformed.lum = totalLum;
                //triTransformed.col = triTransformed.base;
                triViewed.p[0] = matView * triTransformed.p[0];
                triViewed.p[1] = matView * triTransformed.p[1];
                triViewed.p[2] = matView * triTransformed.p[2];
                triViewed.t[0] = triTransformed.t[0];
                triViewed.t[1] = triTransformed.t[1];
                triViewed.t[2] = triTransformed.t[2];
                triViewed.texID = triTransformed.texID;
                triViewed.lum   = triTransformed.lum;
                triangle clipped[2];
                int nClipped = clipAgainstPlane(
                    { 0.0f, 0.0f, 0.1f }, { 0.0f, 0.0f, 1.0f },
                    triViewed, clipped[0], clipped[1]);
                // We may end up with multiple triangles form the clip, so project as
                // required
                for (int n = 0; n < nClipped; ++n)
                {
                    // Project triangles from 3D --> 2D
                    triProjected.p[0] = matProj * clipped[n].p[0];
                    triProjected.p[1] = matProj * clipped[n].p[1];
                    triProjected.p[2] = matProj * clipped[n].p[2];
                    triProjected.col   = triTransformed.col;
                    triProjected.texID = clipped[n].texID;
                    triProjected.lum   = clipped[n].lum;
                    
                    triProjected.t[0] = clipped[n].t[0];
					triProjected.t[1] = clipped[n].t[1];
					triProjected.t[2] = clipped[n].t[2];


					triProjected.t[0].u = triProjected.t[0].u / triProjected.p[0].w;
					triProjected.t[1].u = triProjected.t[1].u / triProjected.p[1].w;
					triProjected.t[2].u = triProjected.t[2].u / triProjected.p[2].w;

					triProjected.t[0].v = triProjected.t[0].v / triProjected.p[0].w;
					triProjected.t[1].v = triProjected.t[1].v / triProjected.p[1].w;
					triProjected.t[2].v = triProjected.t[2].v / triProjected.p[2].w;

					triProjected.t[0].w = 1.0f / triProjected.p[0].w;
					triProjected.t[1].w = 1.0f / triProjected.p[1].w;
					triProjected.t[2].w = 1.0f / triProjected.p[2].w;

                    triProjected.p[0] = triProjected.p[0] / triProjected.p[0].w;
                    triProjected.p[1] = triProjected.p[1] / triProjected.p[1].w;
                    triProjected.p[2] = triProjected.p[2] / triProjected.p[2].w;

                    vec3d vOffsetView = { 1.0f, 1.0f, 0.0f };
                    for (int k = 0; k < 3; ++k)
                    {
                        triProjected.p[k] = triProjected.p[k] + vOffsetView;
                        triProjected.p[k].x *= 0.5f * render_state.width;
                        triProjected.p[k].y *= 0.5f * render_state.height;
                    }

                    localList.push_back(triProjected);
                }
            }
        }

#pragma omp critical
        vecTrianglesToRaster.insert(vecTrianglesToRaster.end(),
            localList.begin(), localList.end());
    } // end parallel region

    /*std::sort(std::execution::par_unseq,
        vecTrianglesToRaster.begin(),
        vecTrianglesToRaster.end(),
        [](const triangle& t1, const triangle& t2)
        {
            float z1 = (t1.p[0].z + t1.p[1].z + t1.p[2].z) / 3.0f;
            float z2 = (t2.p[0].z + t2.p[1].z + t2.p[2].z) / 3.0f;
            return z1 > z2;
        });*/

    for (auto& triToRaster : vecTrianglesToRaster)
    {
        triangle clipped[2];
        std::list<triangle> listTriangles;
        listTriangles.push_back(triToRaster);

        int nNewTriangles = 1;
        for (int p = 0; p < 4; ++p)
        {
            while (nNewTriangles > 0)
            {
                triangle test = listTriangles.front();
                listTriangles.pop_front();
                --nNewTriangles;

                int nTrisToAdd = 0;
                switch (p)
                {
                case 0: nTrisToAdd = clipAgainstPlane({ 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }, test, clipped[0], clipped[1]); break;
                case 1: nTrisToAdd = clipAgainstPlane({ 0.0f, (float)render_state.height - 1, 0.0f }, { 0.0f, -1.0f, 0.0f }, test, clipped[0], clipped[1]); break;
                case 2: nTrisToAdd = clipAgainstPlane({ 0.0f, 0.0f, 0.0f }, { 1.0f, 0.0f, 0.0f }, test, clipped[0], clipped[1]); break;
                case 3: nTrisToAdd = clipAgainstPlane({ (float)render_state.width - 1, 0.0f, 0.0f }, { -1.0f, 0.0f, 0.0f }, test, clipped[0], clipped[1]); break;
                }

                for (int w = 0; w < nTrisToAdd; ++w)
                    listTriangles.push_back(clipped[w]);
            }
            nNewTriangles = (int)listTriangles.size();
        }
        for (auto& t : listTriangles)
        {
            Texture* tex = textureManager->getTexture(t.texID);
            if (!tex)
                fill_triangle(t.p[0].x, t.p[0].y, t.p[1].x, t.p[1].y, t.p[2].x, t.p[2].y, t.col);
            else
                texture_triangle(t, tex);
        }
    }
    //draw_rect(cursorx, cursory, 1.0f, 1.0f, 0xffffff);
}
