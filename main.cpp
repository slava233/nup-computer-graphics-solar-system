#define STB_IMAGE_IMPLEMENTATION

#include <GL/glut.h>
#include <sstream>

#include "OBJ_Loader.h"     // https://github.com/Bly7/OBJ-Loader/blob/master/Source/OBJ_Loader.h
#include "stb_image.h"      // https://github.com/nothings/stb/blob/master/stb_image.h

#define PATH_TO_PROJ "/home/svyat/CLionProjects/computer-graphics-NUP/HW3/"
#define PI 3.14159265f

class Camera {

private:

    // Camera direction
    float lx = 0.0f, lz = -1.0f;

    // Camera position
    float x = 0.0f, y = 1.0f, z = 5.0f;

    // Camera angle
    float angle = 0.0f;

    // Delta angle for rotating camera
    float angle_step = 0.05f;

    // Delta distance for moving camera
    float move_step = 0.5f;

public:

    void set_camera() const {
        gluLookAt(x, y, z,
                  x + lx, y, z + lz,
                  0.0f, 1.0f, 0.0f);
    }

    void rotate_camera(const int rotation_side) {
        angle = angle + static_cast<float>(rotation_side) * angle_step;
        lx = sin(angle);
        lz = -cos(angle);
    }

    void move_camera(const int move_direction) {
        x = x + static_cast<float>(move_direction) * lx * move_step;
        z = z + static_cast<float>(move_direction) * lz * move_step;
    }
};

class Planet {

private:

    int place;

    float rotate_meridian;
    std::vector<float> rotate_meridian_vec;

    float rotate_meridian_speed;
    float rotate_across_sun_speed;

    float scale;

    std::string path_to_obj_dir;

    std::vector<GLuint> textures_ids;
    std::vector<objl::Mesh> meshes;

    void rotating_meridian() const {
        glRotatef(rotate_meridian,
                     rotate_meridian_vec[0],
                     rotate_meridian_vec[1],
                     rotate_meridian_vec[2]);
    }

    void rotating_across_meridian(const float t) const { glRotatef(rotate_meridian_speed * t, 0, 1, 0); }

    void translating_and_rotating_across_the_sun() const {
        const float r = 2.0f * static_cast<float>(place);
        glTranslatef(r, 0, r);
        glRotatef(rotate_across_sun_speed, 0, 1, 0);
    }

public:

    Planet(std::string folder_name,
           int place,
           float rotate_meridian = 0,
           float rotate_meridian_speed = 10,
           std::vector<float> rotate_meridian_vec = {0, 0, 0},
           float scale = 1000) : place(place),
                                 rotate_meridian(rotate_meridian),
                                 rotate_meridian_vec(std::move(rotate_meridian_vec)),
                                 rotate_meridian_speed(rotate_meridian_speed),
                                 scale(scale) {
        if (place != 0)
            rotate_across_sun_speed = 2.0f * PI / (10.0f * static_cast<float>(place) * 0.65f);
        else
            rotate_across_sun_speed = 0;

        std::stringstream path_to_proj, path_to_solar_system, path_to_planet_dir;
        path_to_proj << PATH_TO_PROJ;
        path_to_solar_system << path_to_proj.str() << "solar_system/";
        path_to_planet_dir << path_to_solar_system.str() << folder_name << "/";

        path_to_obj_dir = path_to_planet_dir.str();

        objl::Loader loader;
        std::string obj_path = path_to_planet_dir.str() + folder_name + ".obj";

        loader.LoadFile(obj_path);

        for (int i = 0; i < loader.LoadedMeshes.size(); i++) meshes.push_back(loader.LoadedMeshes[i]);
    }

    void setup_textures() {
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClearDepth(1.0f);
        glEnable(GL_TEXTURE_2D);
        glEnable(GL_DEPTH_TEST);
        glDepthFunc(GL_LEQUAL);

        for (int i = 0; i < meshes.size(); i++) {
            std::string path_to_image = path_to_obj_dir + meshes[i].MeshMaterial.map_Ka;

            int width, height, channels;

            unsigned char *img = stbi_load(path_to_image.c_str(), &width, &height, &channels, 0);

            GLuint tmp;

            glGenTextures(1, &tmp);
            glBindTexture(GL_TEXTURE_2D, tmp);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, img);
            glBindTexture(GL_TEXTURE_2D, 0);

            textures_ids.push_back(std::move(tmp));

            stbi_image_free(img);
        }
    }

    void draw(float t) {
        glPushMatrix();

        rotating_across_meridian(t);
        translating_and_rotating_across_the_sun();
        rotating_meridian();

        glScalef(1.0f / scale, 1.0f / scale, 1.0f / scale);

        for (int i = 0; i < meshes.size(); i++) {
            glBindTexture(GL_TEXTURE_2D, textures_ids[i]);

            for (int j = 0; j < meshes[i].Indices.size() - 3; j += 3) {
                std::vector<int> vertexes = {};

                vertexes.push_back(meshes[i].Indices[j]);
                vertexes.push_back(meshes[i].Indices[j + 1]);
                vertexes.push_back(meshes[i].Indices[j + 2]);

                glBegin(GL_TRIANGLES);

                for (const auto &k: vertexes) {
                    glTexCoord2f(meshes[i].Vertices[k].TextureCoordinate.X,
                                 meshes[i].Vertices[k].TextureCoordinate.Y);

                    glVertex3f(meshes[i].Vertices[k].Position.X,
                               meshes[i].Vertices[k].Position.Y,
                               meshes[i].Vertices[k].Position.Z);
                }

                glEnd();
            }

            glBindTexture(GL_TEXTURE_2D, 0);
        }

        glPopMatrix();
    }
};

class SolarSystem {

private:

    std::vector<Planet> planets;

    std::vector<std::string> names_of_planet = {
            "sun",
            "mercury",
            "venus",
            "earth",
            "mars",
            "jupiter",
            "saturn",
            "uranus",
            "neptune"
    };

    std::vector<float> planets_rotate_meridian = {
            90, 90, 90,
            90, 90, 90,
            90, 90, 90,
    };

    std::vector<float> planets_rotate_meridian_speed = {
            1300, 666, 270,
            166, 88, 13,
            5, 1.67, 1
    };

    std::vector<std::vector<float>> planets_rotate_meridian_vec = {
            {1, 0, 0},
            {1, 0, 0},
            {1, 0, 0},
            {1, 0, 0},
            {1, 0, 0},
            {1, 0, 0},
            {1, 0, 0},
            {1, 0, 0},
            {1, 0, 0},
    };

    std::vector<float> planets_scale = {
            100.0f, 3000.0f, 2000.0f,
            2000.0f, 2000.0f, 500.0f,
            500.0f, 1000.0f, 1000.0f,
    };

public:

    SolarSystem() {
        for (int i = 0; i < 9; i++)
            planets.emplace_back(names_of_planet[i],
                                2 * i,
                                planets_rotate_meridian[i],
                                planets_rotate_meridian_speed[i],
                                planets_rotate_meridian_vec[i],
                                planets_scale[i]);
    }

    void setup_textures() { for (auto &i : planets) i.setup_textures(); }

    void draw(const float t) { for (auto &i : planets) i.draw(t); }
};

Camera camera;

SolarSystem solarSystem = SolarSystem();

void changeSize(const int w, const int h) {
    const float ratio = static_cast<float>(w) * 1.0f / (h ? static_cast<float>(h) : 1.0f);

    glMatrixMode(GL_PROJECTION);

    glLoadIdentity();
    glViewport(0, 0, w, h);
    gluPerspective(45.0f, ratio, 0.1f, 200.0f);

    glMatrixMode(GL_MODELVIEW);
}

void renderScene() {
    const int ms = glutGet(GLUT_ELAPSED_TIME);
    const float t = static_cast<float>(ms) / 1000.0f;

    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glLoadIdentity();

    camera.set_camera();
    glTranslatef(0.0, 0.0, -20.0);
    solarSystem.draw(t);

    glutSwapBuffers();
}

void processNormalKeys(const unsigned char key, int x, int y) { if (key == 27) exit(0); }

void processSpecialKeys(const int key, int xx, int yy) {
    switch (key) {
        case GLUT_KEY_LEFT :
            camera.rotate_camera(-1);
            break;
        case GLUT_KEY_RIGHT :
            camera.rotate_camera(1);
            break;
        case GLUT_KEY_UP :
            camera.move_camera(1);
            break;
        case GLUT_KEY_DOWN :
            camera.move_camera(-1);
            break;
        default:
            break;
    }
}

int main(int argc, char **argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DEPTH | GLUT_DOUBLE | GLUT_RGBA);
    glutInitWindowPosition(600, 600);
    glutInitWindowSize(500, 500);
    glutCreateWindow("Solar System");

    solarSystem.setup_textures();

    glutDisplayFunc(renderScene);
    glutReshapeFunc(changeSize);
    glutIdleFunc(renderScene);
    glutKeyboardFunc(processNormalKeys);
    glutSpecialFunc(processSpecialKeys);

    glEnable(GL_DEPTH_TEST);

    glutMainLoop();

    return 0;
}