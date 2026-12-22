#include "collision.hpp"
#include "physics/PhysicsGeometry.hpp"
#include <cassert>
#include <cmath>
#include <iostream>

bool approximatelyEqual(float actual, float expected)
{
    return std::fabs(actual - expected) < 0.001f;
}

void testBallGroundCollision()
{
    Body ground;
    ground.setRectangleBody(PhysicsGeometry::fieldWidth, 100.0f);
    ground.setBodyType(Body::bodyType::STATIC);
    ground.setPosition(PhysicsGeometry::fieldWidth / 2.0f, PhysicsGeometry::groundY + 50.0f);

    Body ball;
    ball.setCircleBody(PhysicsGeometry::ballRadius);
    ball.setBodyType(Body::bodyType::DYNAMIC);
    // Pelota penetrando 10 px en el suelo
    ball.setPosition(PhysicsGeometry::fieldWidth / 2.0f, PhysicsGeometry::groundY - PhysicsGeometry::ballRadius + 10.0f);
    ball.setVelocity(0.0f, 300.0f);

    Collision::Contact contact = Collision::detectCircleAABB(ball, ground);
    assert(contact.isColliding);
    assert(approximatelyEqual(contact.normal.x, 0.0f));
    assert(approximatelyEqual(contact.normal.y, -1.0f));
    assert(approximatelyEqual(contact.penetration, 10.0f));

    Collision::resolveContact(ball, ground, contact, 0.8f);
    // Tras resolver, la pelota queda apoyada justo en la superficie del suelo y rebota hacia arriba
    assert(approximatelyEqual(ball.getPosition().y, PhysicsGeometry::groundY - PhysicsGeometry::ballRadius));
    assert(ball.getVelocity().y < 0.0f);
    assert(approximatelyEqual(ball.getVelocity().y, -240.0f));
}

void testBallPlayerCollision()
{
    Body player;
    player.setRectangleBody(PhysicsGeometry::playerWidth, PhysicsGeometry::playerHeight);
    player.setBodyType(Body::bodyType::ANIMATED);
    player.setPosition(300.0f, PhysicsGeometry::groundY - PhysicsGeometry::playerHeight / 2.0f);
    player.setVelocity(0.0f, 0.0f);

    Body ball;
    ball.setCircleBody(PhysicsGeometry::ballRadius);
    ball.setBodyType(Body::bodyType::DYNAMIC);
    float rightFace = player.getPosition().x + PhysicsGeometry::playerWidth / 2.0f;
    // Pelota chocando de frente contra el lado derecho del jugador (5 px dentro)
    ball.setPosition(rightFace + PhysicsGeometry::ballRadius - 5.0f, player.getPosition().y);
    ball.setVelocity(-200.0f, 0.0f);

    Collision::Contact contact = Collision::detectCircleAABB(ball, player);
    assert(contact.isColliding);
    assert(approximatelyEqual(contact.normal.x, 1.0f));
    assert(approximatelyEqual(contact.normal.y, 0.0f));
    assert(approximatelyEqual(contact.penetration, 5.0f));

    Collision::resolveContact(ball, player, contact, 1.0f);
    // El jugador es ANIMATED (invMass = 0): solo se mueve y rebota la pelota
    assert(approximatelyEqual(player.getPosition().x, 300.0f));
    assert(approximatelyEqual(ball.getPosition().x, rightFace + PhysicsGeometry::ballRadius));
    assert(approximatelyEqual(ball.getVelocity().x, 200.0f));
}

int main()
{
    testBallGroundCollision();
    testBallPlayerCollision();
    std::cout << "Pruebas de colisiones superadas." << std::endl;
    return 0;
}