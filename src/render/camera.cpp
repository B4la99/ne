#include "render/camera.hpp"
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>


static const glm::vec3 worldUp(0.0f, 1.0f, 0.0f);   // "oben" ist immer Y


glm::vec3 Camera::forward() const{
    // Winkel -> Richtung. yaw dreht um die Y-Achse, pitch hebt den Blick.
    return glm::vec3(
         std::sin(yaw) * std::cos(pitch),
         std::sin(pitch),
        -std::cos(yaw) * std::cos(pitch));
}


glm::vec3 Camera::right() const{
    // Kreuzprodukt von "vorne" und "oben" zeigt nach rechts
    return glm::normalize(glm::cross(forward(), worldUp));
}


void Camera::look(float dx, float dy){
    yaw += dx * sens;           // Maus nach rechts = nach rechts drehen
    pitch -= dy * sens;         // Maus nach oben (dy < 0) = nach oben schauen

    // Nicht ueber Kopf: bei 90 Grad gaebe es keine "rechts"-Richtung mehr
    float limit = glm::radians(89.0f);
    pitch = std::clamp(pitch, -limit, limit);
}


void Camera::move(float fwd, float side, float lift, float dt){
    glm::vec3 in(side, lift, fwd);

    // Diagonal (W+D) darf nicht schneller sein als geradeaus
    float len = glm::length(in);
    if(len < 0.0001f) return;   // keine Eingabe
    in /= len;

    glm::vec3 dir = right() * in.x + worldUp * in.y + forward() * in.z;
    pos += dir * speed * dt;    // Strecke = Tempo * Zeit
}


glm::mat4 Camera::view() const{
    // Von pos aus auf den Punkt direkt vor der Kamera schauen
    return glm::lookAt(pos, pos + forward(), worldUp);
}


glm::mat4 Camera::proj(float aspect) const{
    return glm::perspective(glm::radians(fov), aspect, nearPlane, farPlane);
}
