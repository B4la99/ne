#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/constants.hpp>


// Wo steht ein Objekt, wie ist es gedreht, wie gross ist es?
// Das ist die Model-Matrix, nur lesbar aufgeschrieben.
struct Transform{

    glm::vec3 pos = glm::vec3(0.0f);        // Position in der Welt
    glm::vec3 rot = glm::vec3(0.0f);        // Drehung in Radiant um X, Y, Z
    glm::vec3 scale = glm::vec3(1.0f);      // Groesse pro Achse (1 = Originalgroesse)

    // Die Model-Matrix. Gelesen von rechts nach links:
    // erst skalieren, dann drehen, dann verschieben
    glm::mat4 matrix() const{
        glm::mat4 m = glm::translate(glm::mat4(1.0f), pos);
        m = glm::rotate(m, rot.y, glm::vec3(0, 1, 0));
        m = glm::rotate(m, rot.x, glm::vec3(1, 0, 0));
        m = glm::rotate(m, rot.z, glm::vec3(0, 0, 1));
        return glm::scale(m, scale);
    }

};
