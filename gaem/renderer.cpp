global_variable float render_scale = 0.01f;

u32 palette[6] = {0xffff00, 0x00ffff, 0xff00ff, 0xff0000, 0x00ff00, 0x0000ff};

/*
inline u32 height_to_rgb(float h)
{
	float ma = 1.3f;
	h = std::clamp(h, 0.f, ma*2.0f);

	u8 r{}, g{}, b{};

	if (h <= ma) {
		float t = h/ma;
		r = static_cast<uint8_t>(255 * (1.0f - t));
		g = static_cast<uint8_t>(255 * t);
		b = 0;
	}
	else {
		float t = (h - ma)/ma;
		r = 0;
		g = static_cast<u8>(255 * (1.0f - t));
		b = static_cast<u8>(255 * t);
	}

	return  (static_cast<u32>(r) << 16) |
		(static_cast<u32>(g) << 8) |
		(static_cast<u32>(b));
}
*/

struct Texture
{
	vector<u32> img;
	int width, height, channel;
	
	u32 sample(float u, float v)
	{
		if (u < 0) u = 0.0f; if (u > 1) u = 1.0f;
		if (v < 0) v = 0.0f; if (v > 1) v = 1.0f;

		int x = (int)(u * (width - 1));
		int y = (int)(v * (height - 1));

		return img[y * width + x];
	}
};

struct vec2d
{
	float u, v, w = 1.0f;
	vec2d(float u1, float v1) : u(u1), v(v1) {}
	vec2d() : u(0.0f), v(0.0f) {}
};

struct vec3d
{
	float x, y, z, w;

	vec3d(float x1, float y1, float z1) : x(x1), y(y1), z(z1), w(1.0f) {}
	vec3d() : x(0), y(0), z(0), w(1.0f) {}
};

struct Light {
	vec3d dir;
	float intensity;
};

struct triangle
{
	vec3d p[3];
	vec2d t[3];
	u8 texID = 255; //255 means no texture
	u32    base = 0xffffff;   // default stays fine
	u32    col;
	float  lum = 1.0f;

	triangle(const vec3d& a, const vec3d& b, const vec3d& c, u32 color = 0xffffff)
		: p{ a, b, c }, base(color) {}

	triangle(const vec3d& a, const vec3d& b, const vec3d& c, const vec2d& u, const vec2d& v, const vec2d& w)
		: p{ a,b,c }, t{ u,v,w } {}

	triangle(const vec3d& a, const vec3d& b, const vec3d& c, const vec2d& u, const vec2d& v, const vec2d& w, const u8 ID)
		: p{ a,b,c }, t{ u,v,w }, texID(ID) {}

	triangle() = default;
};

struct Mesh
{
	vector<triangle> tris;

};

/*
struct mesh
{
	vector<triangle> tris;

	bool LoadFromObjectFile(string sFilename)
	{
		int count = 0;
		ifstream f(sFilename);
		if (!f.is_open())
			return false;

		vector<vec3d> verts;
		while (!f.eof())
		{
			char line[128];
			f.getline(line, 128);

			strstream s;
			s << line;

			char junk;
			if (line[0] == 'v')
			{
				vec3d v;
				s >> junk >> v.x >> v.y >> v.z;
				verts.push_back(v);
			}

			if (line[0] == 'f')
			{
				int f[3];
				s >> junk >> f[0] >> f[1] >> f[2];
				const vec3d& v1 = verts[f[0] - 1];
				const vec3d& v2 = verts[f[1] - 1];
				const vec3d& v3 = verts[f[2] - 1];

				float h = (v1.y + v2.y + v3.y) / 3.0f;
				u32 col = 0xffffff;
				//col = height_to_rgb(h);

				tris.push_back(triangle(v1, v2, v3, col));
			}
		}
		return true;
	}
};
*/

struct Body
{
	string name;
	u8 meshID;
	vec3d pos   = { 0,0,0 };
	vec3d rot   = { 0,0,0 };
	vec3d scale = { 1,1,1 };

	Body(string n, u8 m, vec3d p = { 0,0,0 }, vec3d r = { 0,0,0 }, vec3d s = { 1,1,1 })
		: name(n), meshID(m), pos(p), rot(r), scale(s) {}
};

struct mat4x4
{
	float m[4][4] = { 0 };
};

// Declared here because rotation() composes matrices before the definition below.
mat4x4 operator*(const mat4x4& m1, const mat4x4& m2);

internal u32
get_color(const triangle& tri, float lum) {
	if (lum > 1) lum = 1.0f;
	// Extract RGB components
	u8 r = ((u8)((tri.base >> 16) & 0xFF) * lum); // Max red (255) scaled by lum
	u8 g = ((u8)((tri.base >> 8) & 0xFF) * lum); // Max green (255) scaled by lum
	u8 b = ((u8)((tri.base) & 0xFF) * lum); // Max blue (255) scaled by lum

	// Pack into a 32-bit color (assuming ARGB or RGBX format)
	return (r << 16) | (g << 8) | b;
}


inline vec3d
operator+(const vec3d& v1, const vec3d& v2)
{
	return { v1.x + v2.x, v1.y + v2.y, v1.z + v2.z };
}

inline vec3d
operator-(const vec3d& v1, const vec3d& v2)
{
	return { v1.x - v2.x, v1.y - v2.y, v1.z - v2.z };
}

inline vec3d
operator*(const vec3d& v1, float k)
{
	return { v1.x * k , v1.y * k , v1.z * k };
}

inline vec3d
operator/(const vec3d& v1, float k)
{
	return { v1.x / k , v1.y / k , v1.z / k };
}

inline float
dot(const vec3d& v1, const vec3d& v2)
{
	return v1.x * v2.x + v1.y * v2.y + v1.z * v2.z;
}

inline float
length(const vec3d& v)
{
	return sqrtf(dot(v, v));
}

inline vec3d
normalize(const vec3d& v)
{
	float l = length(v);
	return v / l;
}

inline vec3d
cross(const vec3d& v1, const vec3d& v2)
{
	vec3d v;
	v.x = v1.y * v2.z - v1.z * v2.y;
	v.y = v1.z * v2.x - v1.x * v2.z;
	v.z = v1.x * v2.y - v1.y * v2.x;
	return v;
}

inline vec3d
operator*(const mat4x4 &m, const vec3d &i)
{
	vec3d v;
	v.x = i.x * m.m[0][0] + i.y * m.m[1][0] + i.z * m.m[2][0] + i.w * m.m[3][0];
	v.y = i.x * m.m[0][1] + i.y * m.m[1][1] + i.z * m.m[2][1] + i.w * m.m[3][1];
	v.z = i.x * m.m[0][2] + i.y * m.m[1][2] + i.z * m.m[2][2] + i.w * m.m[3][2];
	v.w = i.x * m.m[0][3] + i.y * m.m[1][3] + i.z * m.m[2][3] + i.w * m.m[3][3];
	return v;
}

mat4x4 identity()
{
	mat4x4 matrix;
	matrix.m[0][0] = 1.0f;
	matrix.m[1][1] = 1.0f;
	matrix.m[2][2] = 1.0f;
	matrix.m[3][3] = 1.0f;
	return matrix;
}

mat4x4 rotationX(float fAngleRad)
{
	mat4x4 matrix;
	matrix.m[0][0] = 1.0f;
	matrix.m[1][1] = cosf(fAngleRad);
	matrix.m[1][2] = sinf(fAngleRad);
	matrix.m[2][1] = -sinf(fAngleRad);
	matrix.m[2][2] = cosf(fAngleRad);
	matrix.m[3][3] = 1.0f;
	return matrix;
}

mat4x4 rotationY(float fAngleRad)
{
	mat4x4 matrix;
	matrix.m[0][0] = cosf(fAngleRad);
	matrix.m[0][2] = sinf(fAngleRad);
	matrix.m[2][0] = -sinf(fAngleRad);
	matrix.m[1][1] = 1.0f;
	matrix.m[2][2] = cosf(fAngleRad);
	matrix.m[3][3] = 1.0f;
	return matrix;
}

mat4x4 rotationZ(float fAngleRad)
{
	mat4x4 matrix;
	matrix.m[0][0] = cosf(fAngleRad);
	matrix.m[0][1] = sinf(fAngleRad);
	matrix.m[1][0] = -sinf(fAngleRad);
	matrix.m[1][1] = cosf(fAngleRad);
	matrix.m[2][2] = 1.0f;
	matrix.m[3][3] = 1.0f;
	return matrix;
}

mat4x4 translation(float x, float y, float z)
{
	mat4x4 matrix;
	matrix.m[0][0] = 1.0f;
	matrix.m[1][1] = 1.0f;
	matrix.m[2][2] = 1.0f;
	matrix.m[3][3] = 1.0f;
	matrix.m[3][0] = x;
	matrix.m[3][1] = y;
	matrix.m[3][2] = z;
	return matrix;
}

mat4x4 translation(vec3d p) { return translation(p.x, p.y, p.z); }

mat4x4 scale(float sx, float sy, float sz)
{
	mat4x4 matrix;
	matrix.m[0][0] = sx;
	matrix.m[1][1] = sy;
	matrix.m[2][2] = sz;
	matrix.m[3][3] = 1.0f;
	return matrix;
}

mat4x4 scale(vec3d s) { return scale(s.x, s.y, s.z); }

mat4x4 rotation(vec3d r)
{
	return rotationY(r.y) * rotationX(r.x) * rotationZ(r.z);
}

mat4x4 projection(float fFovDegrees, float fAspectRatio, float fNear, float fFar)
{
	float fFovRad = 1.0f / tanf(fFovDegrees * 0.5f / 180.0f * 3.14159f);
	mat4x4 matrix;
	matrix.m[0][0] = fAspectRatio * fFovRad;
	matrix.m[1][1] = fFovRad;
	matrix.m[2][2] = fFar / (fFar - fNear);
	matrix.m[3][2] = (-fFar * fNear) / (fFar - fNear);
	matrix.m[2][3] = 1.0f;
	matrix.m[3][3] = 0.0f;
	return matrix;
}

mat4x4 operator*(const mat4x4& m1, const mat4x4& m2)
{
	mat4x4 matrix;
	for (int c = 0; c < 4; c++)
		for (int r = 0; r < 4; r++)
			matrix.m[r][c] = m1.m[r][0] * m2.m[0][c] + m1.m[r][1] * m2.m[1][c] + m1.m[r][2] * m2.m[2][c] + m1.m[r][3] * m2.m[3][c];
	return matrix;
}

mat4x4 pointAt(const vec3d& pos, const vec3d& target, const vec3d& up)
{
	// Calculate new forward direction
	vec3d newForward = target - pos;
	newForward = normalize(newForward);

	// Calculate new Up direction
	vec3d a = newForward * dot(up, newForward);
	vec3d newUp = up - a;
	newUp = normalize(newUp);

	// New Right direction is easy, its just cross product
	vec3d newRight = cross(newUp, newForward);

	// Construct Dimensioning and Translation Matrix	
	mat4x4 matrix;
	matrix.m[0][0] = newRight.x;	matrix.m[0][1] = newRight.y;	matrix.m[0][2] = newRight.z;	matrix.m[0][3] = 0.0f;
	matrix.m[1][0] = newUp.x;		matrix.m[1][1] = newUp.y;		matrix.m[1][2] = newUp.z;		matrix.m[1][3] = 0.0f;
	matrix.m[2][0] = newForward.x;	matrix.m[2][1] = newForward.y;	matrix.m[2][2] = newForward.z;	matrix.m[2][3] = 0.0f;
	matrix.m[3][0] = pos.x;			matrix.m[3][1] = pos.y;			matrix.m[3][2] = pos.z;			matrix.m[3][3] = 1.0f;
	return matrix;

}

mat4x4 quickInverse(const mat4x4& m) // Only for Rotation/Translation Matrices
{
	mat4x4 matrix;
	matrix.m[0][0] = m.m[0][0]; matrix.m[0][1] = m.m[1][0]; matrix.m[0][2] = m.m[2][0]; matrix.m[0][3] = 0.0f;
	matrix.m[1][0] = m.m[0][1]; matrix.m[1][1] = m.m[1][1]; matrix.m[1][2] = m.m[2][1]; matrix.m[1][3] = 0.0f;
	matrix.m[2][0] = m.m[0][2]; matrix.m[2][1] = m.m[1][2]; matrix.m[2][2] = m.m[2][2]; matrix.m[2][3] = 0.0f;
	matrix.m[3][0] = -(m.m[3][0] * matrix.m[0][0] + m.m[3][1] * matrix.m[1][0] + m.m[3][2] * matrix.m[2][0]);
	matrix.m[3][1] = -(m.m[3][0] * matrix.m[0][1] + m.m[3][1] * matrix.m[1][1] + m.m[3][2] * matrix.m[2][1]);
	matrix.m[3][2] = -(m.m[3][0] * matrix.m[0][2] + m.m[3][1] * matrix.m[1][2] + m.m[3][2] * matrix.m[2][2]);
	matrix.m[3][3] = 1.0f;
	return matrix;
}

vec3d intersectPlane(vec3d& plane_p, vec3d& plane_n, vec3d& lineStart, vec3d& lineEnd, float &t)
{
	plane_n = normalize(plane_n);
	float plane_d = -dot(plane_n, plane_p);
	float ad = dot(lineStart, plane_n);
	float bd = dot(lineEnd, plane_n);
	t = (-plane_d - ad) / (bd - ad);
	vec3d lineStartToEnd = lineEnd - lineStart;
	vec3d lineToIntersect = lineStartToEnd * t;
	return lineStart + lineToIntersect;
}

int clipAgainstPlane(vec3d plane_p, vec3d plane_n, triangle& in_tri, triangle& out_tri1, triangle& out_tri2)
{
	// Make sure plane normal is indeed normal
	plane_n = normalize(plane_n);

	// Return signed shortest distance from point to plane, plane normal must be normalised
	auto dist = [&](vec3d& p)
	{
		return dot(plane_n, p) - dot(plane_n, plane_p);
	};

	// Create two temporary storage arrays to classify points either side of plane
	// If distance sign is positive, point lies on "inside" of plane
	vec3d* inside_points[3];  int nInsidePointCount = 0;
	vec3d* outside_points[3]; int nOutsidePointCount = 0;
	vec2d* inside_tex[3]; int nInsideTexCount = 0;
	vec2d* outside_tex[3]; int nOutsideTexCount = 0;


	// Get signed distance of each point in triangle to plane
	float d0 = dist(in_tri.p[0]);
	float d1 = dist(in_tri.p[1]);
	float d2 = dist(in_tri.p[2]);

	if (d0 >= 0) { inside_points[nInsidePointCount++] = &in_tri.p[0]; inside_tex[nInsideTexCount++] = &in_tri.t[0]; }
	else {
		outside_points[nOutsidePointCount++] = &in_tri.p[0]; outside_tex[nOutsideTexCount++] = &in_tri.t[0];
	}
	if (d1 >= 0) {
		inside_points[nInsidePointCount++] = &in_tri.p[1]; inside_tex[nInsideTexCount++] = &in_tri.t[1];
	}
	else {
		outside_points[nOutsidePointCount++] = &in_tri.p[1];  outside_tex[nOutsideTexCount++] = &in_tri.t[1];
	}
	if (d2 >= 0) {
		inside_points[nInsidePointCount++] = &in_tri.p[2]; inside_tex[nInsideTexCount++] = &in_tri.t[2];
	}
	else {
		outside_points[nOutsidePointCount++] = &in_tri.p[2];  outside_tex[nOutsideTexCount++] = &in_tri.t[2];
	}

	// Now classify triangle points, and break the input triangle into 
	// smaller output triangles if required. There are four possible
	// outcomes...

	if (nInsidePointCount == 0)
	{
		// All points lie on the outside of plane, so clip whole triangle
		// It ceases to exist

		return 0; // No returned triangles are valid
	}

	if (nInsidePointCount == 3)
	{
		// All points lie on the inside of plane, so do nothing
		// and allow the triangle to simply pass through
		out_tri1 = in_tri;

		return 1; // Just the one returned original triangle is valid
	}

	if (nInsidePointCount == 1 && nOutsidePointCount == 2)
	{
		// Triangle should be clipped. As two points lie outside
		// the plane, the triangle simply becomes a smaller triangle

		// Copy appearance info to new triangle
		out_tri1.col   = in_tri.col;
		out_tri1.texID = in_tri.texID;
		out_tri1.lum   = in_tri.lum;
		//out_tri1.col = 0x0000ff;

		//out_tri1.sym = in_tri.sym;

		// The inside point is valid, so keep that...
		out_tri1.p[0] = *inside_points[0];
		out_tri1.t[0] = *inside_tex[0];

		// but the two new points are at the locations where the 
		// original sides of the triangle (lines) intersect with the plane
		float t;
		out_tri1.p[1] = intersectPlane(plane_p, plane_n, *inside_points[0], *outside_points[0], t);
		out_tri1.t[1].u = t * (outside_tex[0]->u - inside_tex[0]->u) + inside_tex[0]->u;
		out_tri1.t[1].v = t * (outside_tex[0]->v - inside_tex[0]->v) + inside_tex[0]->v;
		out_tri1.t[1].w = t * (outside_tex[0]->w - inside_tex[0]->w) + inside_tex[0]->w;

		out_tri1.p[2] = intersectPlane(plane_p, plane_n, *inside_points[0], *outside_points[1], t);
		out_tri1.t[2].u = t * (outside_tex[1]->u - inside_tex[0]->u) + inside_tex[0]->u;
		out_tri1.t[2].v = t * (outside_tex[1]->v - inside_tex[0]->v) + inside_tex[0]->v;
		out_tri1.t[2].w = t * (outside_tex[1]->w - inside_tex[0]->w) + inside_tex[0]->w;

		return 1; // Return the newly formed single triangle
	}

	if (nInsidePointCount == 2 && nOutsidePointCount == 1)
	{
		// Triangle should be clipped. As two points lie inside the plane,
		// the clipped triangle becomes a "quad". Fortunately, we can
		// represent a quad with two new triangles

		// Copy appearance info to new triangles
		out_tri1.col   = in_tri.col;
		out_tri1.texID = in_tri.texID;
		out_tri1.lum   = in_tri.lum;
		//out_tri1.col = 0xff0000;
		out_tri2.col   = in_tri.col;
		out_tri2.texID = in_tri.texID;
		out_tri2.lum   = in_tri.lum;
		//out_tri2.col = 0x00ff00;

		out_tri1.p[0] = *inside_points[0];
		out_tri1.p[1] = *inside_points[1];
		out_tri1.t[0] = *inside_tex[0];
		out_tri1.t[1] = *inside_tex[1];

		float t;
		out_tri1.p[2] = intersectPlane(plane_p, plane_n, *inside_points[0], *outside_points[0], t);
		out_tri1.t[2].u = t * (outside_tex[0]->u - inside_tex[0]->u) + inside_tex[0]->u;
		out_tri1.t[2].v = t * (outside_tex[0]->v - inside_tex[0]->v) + inside_tex[0]->v;
		out_tri1.t[2].w = t * (outside_tex[0]->w - inside_tex[0]->w) + inside_tex[0]->w;

		// The second triangle is composed of one of he inside points, a
		// new point determined by the intersection of the other side of the 
		// triangle and the plane, and the newly created point above
		out_tri2.p[0] = *inside_points[1];
		out_tri2.t[0] = *inside_tex[1];
		out_tri2.p[1] = out_tri1.p[2];
		out_tri2.t[1] = out_tri1.t[2];
		out_tri2.p[2] = intersectPlane(plane_p, plane_n, *inside_points[1], *outside_points[0], t);
		out_tri2.t[2].u = t * (outside_tex[0]->u - inside_tex[1]->u) + inside_tex[1]->u;
		out_tri2.t[2].v = t * (outside_tex[0]->v - inside_tex[1]->v) + inside_tex[1]->v;
		out_tri2.t[2].w = t * (outside_tex[0]->w - inside_tex[1]->w) + inside_tex[1]->w;
		return 2; // Return two newly formed triangles which form a quad
	}

	return 0;
}


internal void clear_screen(u32 color)
{
	#pragma omp parallel for
		for (int y = 0; y < render_state.height; ++y)
		{
			u32* row = (u32*)render_state.memory + y * render_state.width;
			
			for (int x = 0; x < render_state.width; ++x)
				
			{
				row[x] = color + y/10;
				//pDepthBuffer[y*render_state.width+x]=0.0f;
			}
		}
		
}

/*
Legacy framebuffer-gradient experiment. Kept disabled for reference.
internal void clear_screen(u32 color) {
	u32* pixel = (u32*)render_state.memory;
	for (int y = 0; y < render_state.height; y++) {
		for (int x = 0; x < render_state.width; x++) {
			*pixel++ = color + y / 10;
		}
	}
}
*/

internal void 
draw_rect_in_pixels(int x0, int y0, int x1, int y1, u32 color) {

	x0 = clamp(0, x0, render_state.width);
	x1 = clamp(0, x1, render_state.width);
	y0 = clamp(0, y0, render_state.height);
	y1 = clamp(0, y1, render_state.height);
	for (int y = y0; y < y1; y++) {
		u32* pixel = (u32*)render_state.memory + x0 + y * render_state.width;
		for (int x = x0; x < x1; x++) {
			*pixel++ = color;
		}
	}
}


internal void 
draw_line_in_pixels(int x0, int y0, int x1, int y1, u32 color, int thickness) {
	x0 = clamp(0, x0, render_state.width);
	x1 = clamp(0, x1, render_state.width);
	y0 = clamp(0, y0, render_state.height);
	y1 = clamp(0, y1, render_state.height);
	int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
	int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
	int err = dx + dy, e2;

	int half_thickness = thickness / 2;

	while (true) {
		// Draw a thicker line by filling a small rectangle at each point
		for (int i = -half_thickness; i <= half_thickness; i++) {
			for (int j = -half_thickness; j <= half_thickness; j++) {
				int px = x0 + i, py = y0 + j;
				if (px >= 0 && px < render_state.width && py >= 0 && py < render_state.height) {
					((u32*)render_state.memory)[px + py * render_state.width] = color;
				}
			}
		}

		if (x0 == x1 && y0 == y1) break; // Exit when reaching the end

		e2 = 2 * err;
		if (e2 >= dy) { err += dy; x0 += sx; }
		if (e2 <= dx) { err += dx; y0 += sy; }
	}
}



internal void
draw_rect(float x, float y, float half_size_x, float half_size_y, u32 color) {
	
	x *= render_state.height*render_scale;
	y *= render_state.height * render_scale;
	half_size_x *= render_state.height * render_scale;
	half_size_y *= render_state.height * render_scale;

	//centering
	x += render_state.width / 2.f;
	y += render_state.height / 2.f;
	
	int x0 = x - half_size_x;
	int x1 = x + half_size_x;
	int y0 = y - half_size_y;
	int y1 = y + half_size_y;

	draw_rect_in_pixels(x0, y0, x1, y1, color);
}

internal void
draw_line(float x1, float y1, float x2, float y2, u32 color, int thickness) {
	x1 *= render_state.width * render_scale;
	y1 *= render_state.height * render_scale;
	x2 *= render_state.width * render_scale;
	y2 *= render_state.height * render_scale;

	x1 += render_state.width / 2.f;
	y1 += render_state.height / 2.f;
	x2 += render_state.width / 2.f;
	y2 += render_state.height / 2.f;

	draw_line_in_pixels((int)x1,(int)y1,(int)x2,(int)y2,color,thickness);
}

internal void
draw_triangle_new(int x1, int y1, int x2, int y2, int x3, int y3, u32 color, int thickness)
{
	draw_line_in_pixels(x1, y1, x2, y2, color, thickness);
	draw_line_in_pixels(x2, y2, x3, y3, color, thickness);
	draw_line_in_pixels(x3, y3, x1, y1, color, thickness);
}

internal void
fill_triangle(int x1, int y1, int x2, int y2, int x3, int y3, u32 color)
{
	// Sort vertices by y-coordinate (y1 <= y2 <= y3)
	if (y1 > y2) { swap(x1, x2); swap(y1, y2); }
	if (y1 > y3) { swap(x1, x3); swap(y1, y3); }
	if (y2 > y3) { swap(x2, x3); swap(y2, y3); }

	// Edge cases
	if (y1 == y2 && y2 == y3) return; // All points on same line, no area to fill

	// Calculate inverse slopes
	float inv_slope1 = (y1 != y2) ? (float)(x2 - x1) / (y2 - y1) : 0;
	float inv_slope2 = (y2 != y3) ? (float)(x3 - x2) / (y3 - y2) : 0;
	float inv_slope3 = (y1 != y3) ? (float)(x3 - x1) / (y3 - y1) : 0;

	// Function to draw horizontal spans
	auto draw_span = [&](int x_start, int x_end, int y) {
		if (y < 0 || y >= render_state.height) return;
		if (x_start > x_end) swap(x_start, x_end);
		x_start = clamp(0, x_start, render_state.width - 1);
		x_end = clamp(0, x_end, render_state.width - 1);

		u32* pixel = (u32*)render_state.memory + x_start + y * render_state.width;
		for (int x = x_start; x <= x_end; x++) {
			*pixel++ = color;
		}
	};

	// bottom part
	if (y1 != y2) {
		float xL = x1, xR = x1, mL=min(inv_slope1,inv_slope3), mR=max(inv_slope1,inv_slope3);
		for (int y = y1; y < y2; y++) {
			draw_span((int)xL, (int)xR, y);
			xL += mL;
			xR += mR;
		}
	}

	// upper part
	if (y2 != y3) {
		float xL = x3, xR = x3, mL = min(inv_slope2, inv_slope3), mR = max(inv_slope2, inv_slope3);
		for (int y = y3; y >= y2; y--) {
			draw_span((int)xL, (int)xR, y);
			xL -= mL;
			xR -= mR;
		}
	}
}

internal void
draw_image(Texture &tex)
{
#pragma omp parallel for
	for (int y = 0; y < render_state.height; ++y)
	{
		u32* row = (u32*)render_state.memory + y * render_state.width;
	    int src_y = y * tex.height / render_state.height;
		for (int x = 0; x < render_state.width; ++x)
		{
			row[x] = tex.img[src_y * tex.width + tex.width * x / render_state.width];
			//pDepthBuffer[y*render_state.width+x]=0.0f;
		}
	}
}
internal void
texture_triangle(
	int x1, int y1, float u1, float v1, float w1,
	int x2, int y2, float u2, float v2, float w2,
	int x3, int y3, float u3, float v3, float w3,
	Texture* tex, float lum)
{
	int iLum = (int)(lum * 256.0f);
	if (iLum > 256) iLum = 256;
	if (iLum < 0)   iLum = 0;

	//OutputDebugStringA("main function CALLED\n");
	// Sort vertices by y
	if (y2 < y1) { swap(y1, y2); swap(x1, x2); swap(u1, u2); swap(v1, v2); swap(w1, w2); }
	if (y3 < y1) { swap(y1, y3); swap(x1, x3); swap(u1, u3); swap(v1, v3); swap(w1, w3); }
	if (y3 < y2) { swap(y2, y3); swap(x2, x3); swap(u2, u3); swap(v2, v3); swap(w2, w3); }

	int dy1 = y2 - y1;
	int dx1 = x2 - x1;
	float dv1 = v2 - v1;
	float du1 = u2 - u1;
	float dw1 = w2 - w1;

	int dy2 = y3 - y1;
	int dx2 = x3 - x1;
	float dv2 = v3 - v1;
	float du2 = u3 - u1;
	float dw2 = w3 - w1;

	float dax_step = 0, dbx_step = 0;
	float du1_step = 0, dv1_step = 0, dw1_step = 0;
	float du2_step = 0, dv2_step = 0, dw2_step = 0;

	if (dy1) dax_step = dx1 / (float)abs(dy1);
	if (dy2) dbx_step = dx2 / (float)abs(dy2);

	if (dy1) { du1_step = du1 / (float)abs(dy1); dv1_step = dv1 / (float)abs(dy1); dw1_step = dw1 / (float)abs(dy1); }
	if (dy2) { du2_step = du2 / (float)abs(dy2); dv2_step = dv2 / (float)abs(dy2); dw2_step = dw2 / (float)abs(dy2); }

	auto put_pixel = [&](int x, int y, u32 color) {
		if (x < 0 || x >= render_state.width || y < 0 || y >= render_state.height) return;
		((u32*)render_state.memory)[y * render_state.width + x] = color;
	};

	if (dy1)
	{
		//OutputDebugStringA("upper half CALLED\n");
		for (int i = y1; i <= y2; i++)
		{
			int ax = x1 + (float)(i - y1) * dax_step;
			int bx = x1 + (float)(i - y1) * dbx_step;

			float tex_su = u1 + (float)(i - y1) * du1_step;
			float tex_sv = v1 + (float)(i - y1) * dv1_step;
			float tex_sw = w1 + (float)(i - y1) * dw1_step;

			float tex_eu = u1 + (float)(i - y1) * du2_step;
			float tex_ev = v1 + (float)(i - y1) * dv2_step;
			float tex_ew = w1 + (float)(i - y1) * dw2_step;

			if (ax > bx) { swap(ax, bx); swap(tex_su, tex_eu); swap(tex_sv, tex_ev); swap(tex_sw, tex_ew); }

			float tstep = (bx - ax != 0) ? 1.0f / (float)(bx - ax) : 1.0f;
			float t = 0.0f;

			for (int j = ax; j < bx; j++)
			{
				float tex_u = (1.0f - t) * tex_su + t * tex_eu;
				float tex_v = (1.0f - t) * tex_sv + t * tex_ev;
				float tex_w = (1.0f - t) * tex_sw + t * tex_ew;

				if (tex_w > pDepthBuffer[i*render_state.width+j])
				{
					u32 c = tex->sample(tex_u / tex_w, tex_v / tex_w);
					u32 r = (((c >> 16) & 0xFF) * iLum) >> 8;
					u32 g = (((c >>  8) & 0xFF) * iLum) >> 8;
					u32 b = (( c        & 0xFF) * iLum) >> 8;
					put_pixel(j, i, (r << 16) | (g << 8) | b);
					pDepthBuffer[i * render_state.width + j] = tex_w;
				}

				t += tstep;
			}
		}
	}

	// Lower part of the triangle
	dy1 = y3 - y2;
	dx1 = x3 - x2;
	dv1 = v3 - v2;
	du1 = u3 - u2;
	dw1 = w3 - w2;

	if (dy1) dax_step = dx1 / (float)abs(dy1);
	if (dy2) dbx_step = dx2 / (float)abs(dy2);

	if (dy1) { du1_step = du1 / (float)abs(dy1); dv1_step = dv1 / (float)abs(dy1); dw1_step = dw1 / (float)abs(dy1); }

	if (dy1)
	{
		//OutputDebugStringA("lower half CALLED\n");
		for (int i = y2; i <= y3; i++)
		{
			int ax = x2 + (float)(i - y2) * dax_step;
			int bx = x1 + (float)(i - y1) * dbx_step;

			float tex_su = u2 + (float)(i - y2) * du1_step;
			float tex_sv = v2 + (float)(i - y2) * dv1_step;
			float tex_sw = w2 + (float)(i - y2) * dw1_step;

			float tex_eu = u1 + (float)(i - y1) * du2_step;
			float tex_ev = v1 + (float)(i - y1) * dv2_step;
			float tex_ew = w1 + (float)(i - y1) * dw2_step;

			if (ax > bx) { swap(ax, bx); swap(tex_su, tex_eu); swap(tex_sv, tex_ev); swap(tex_sw, tex_ew); }

			float tstep = (bx - ax != 0) ? 1.0f / (float)(bx - ax) : 1.0f;
			float t = 0.0f;

			for (int j = ax; j < bx; j++)
			{
				float tex_u = (1.0f - t) * tex_su + t * tex_eu;
				float tex_v = (1.0f - t) * tex_sv + t * tex_ev;
				float tex_w = (1.0f - t) * tex_sw + t * tex_ew;
				
				if (tex_w > pDepthBuffer[i * render_state.width + j])
				{
					u32 c = tex->sample(tex_u / tex_w, tex_v / tex_w);
					u32 r = (((c >> 16) & 0xFF) * iLum) >> 8;
					u32 g = (((c >>  8) & 0xFF) * iLum) >> 8;
					u32 b = (( c        & 0xFF) * iLum) >> 8;
					put_pixel(j, i, (r << 16) | (g << 8) | b);
					pDepthBuffer[i * render_state.width + j] = tex_w;
				}

				t += tstep;
			}
		}
	}
}

inline void texture_triangle(const triangle& t, Texture* tex) {
	texture_triangle(
		t.p[0].x, t.p[0].y, t.t[0].u, t.t[0].v, t.t[0].w,
		t.p[1].x, t.p[1].y, t.t[1].u, t.t[1].v, t.t[1].w,
		t.p[2].x, t.p[2].y, t.t[2].u, t.t[2].v, t.t[2].w,
		tex, t.lum);
}
