// CGT-215-Final-kschein.cpp : This file contains the 'main' function. Program execution begins and ends there.
//
#include <iostream>
#include <SFML/Graphics.hpp>
#include <SFPhysics.h>
#include <vector>

using namespace std;
using namespace sf;
using namespace sfp;

Vector2f GetTextSize(Text text) {
	FloatRect r = text.getGlobalBounds();
	return Vector2f(r.width, r.height);
}

const float ballStartSpeed = 0.5f;
const float ballSpeedIncrease = 0.08f;
const float ballMaxSpeed = 0.7f;

int main()
{
	// Create our window and world with gravity 0,1
	RenderWindow window(VideoMode(1360, 1200), "Breakout");
	World world(Vector2f(0, 0));
	int score = 0;
	int lives = 4;
	bool ballWaiting = false;

	// Create the ball
	PhysicsCircle ball;
	ball.setCenter(Vector2f(680, 900));
	ball.setRadius(15);
	ball.setVelocity(Vector2f(ballStartSpeed, -ballStartSpeed));
	world.AddPhysicsBody(ball);

	// Create the floor
	PhysicsRectangle floor;
	floor.setSize(Vector2f(1360, 20));
	floor.setCenter(Vector2f(680, 1190));
	floor.setStatic(true);
	world.AddPhysicsBody(floor);


	//Create left wall
	PhysicsRectangle leftWall;
	leftWall.setSize(Vector2f(25, 1200));
	leftWall.setCenter(Vector2f(10, 600));
	leftWall.setStatic(true);
	world.AddPhysicsBody(leftWall);

	//Create right wall
	PhysicsRectangle rightWall;
	rightWall.setSize(Vector2f(25, 1200));
	rightWall.setCenter(Vector2f(1350, 600));
	rightWall.setStatic(true);
	world.AddPhysicsBody(rightWall);

	//Create ceiling
	PhysicsRectangle ceiling;
	ceiling.setSize(Vector2f(1450, 20));
	ceiling.setCenter(Vector2f(725, 10));
	ceiling.setStatic(true);
	world.AddPhysicsBody(ceiling);

	//Create paddle
	PhysicsRectangle paddle;
	paddle.setSize(Vector2f(200, 40));
	paddle.setCenter(Vector2f(680, 1000));
	paddle.setStatic(true);
	world.AddPhysicsBody(paddle);

	float paddleSpeed = 0.9f;
	bool paddleWasTouching = false;

	//Create 8 rows of bricks which change color every 2 rows
	vector<PhysicsRectangle> bricks;
	vector<int> brickPoints; //points for each row of bricks
	vector<int> brickHitsRemaining; //hits remaining for each brick
	vector<bool> brickDestroyed; //whether brick has been hit or not

	bricks.reserve(80); //reserve memory for 80 bricks
	brickPoints.reserve(80); //reserve memory for 80 bricks
	brickHitsRemaining.reserve(80); //reserve memory for 80 bricks
	brickDestroyed.reserve(80); //reserve memory for 80 bricks

	//brick creation loop

	for (int row = 0; row < 8; row++) {
		for (int col = 0; col < 10; col++) {

			bricks.push_back(PhysicsRectangle());
			bricks.back().setSize(Vector2f(120, 40));
			bricks.back().setCenter(Vector2f(95 + col * 130, 150 + row * 50));
			bricks.back().setStatic(true);

			// Determine brick strength
			bool strongBrick = false;
			if (row < 2) {
				strongBrick = (col != 4 && col != 9);
			}
			else if (row < 4) {
				strongBrick = (col % 2 == 0);
			}
			else if (row < 6) {
				strongBrick = (col == 2 || col == 7);
			}

			// Assign color and points
			if (row < 2) {
				bricks.back().setFillColor(Color::Red);
				brickPoints.push_back(7);
			}
			else if (row < 4) {
				bricks.back().setFillColor(Color::Yellow);
				brickPoints.push_back(5);
			}
			else if (row < 6) {
				bricks.back().setFillColor(Color::Green);
				brickPoints.push_back(3);
			}
			else {
				bricks.back().setFillColor(Color::Blue);
				brickPoints.push_back(1);
			}

			// Assign number of needed hits based on brick strength
			if (strongBrick) {
				brickHitsRemaining.push_back(2);
			}
			else {
				brickHitsRemaining.push_back(1);
			}

			brickDestroyed.push_back(false);

			world.AddPhysicsBody(bricks.back());
		}
	}



	// Remove ball when collided with floor and decrease lives
	floor.onCollision = [&lives, &ball, &ballWaiting](PhysicsBodyCollisionResult result) {
		if (!ballWaiting) {
			lives--;
			ballWaiting = true;

			// Move ball above paddle
			ball.setCenter(Vector2f(680, 800));

			// Stop until player presses Space
			ball.setVelocity(Vector2f(0, 0));
		}
		};

	// Change ball direction when hitting the edges of the paddle

	paddle.onCollision = [&ball, &paddle, &paddleWasTouching]
	(PhysicsBodyCollisionResult& result) {

		// Make sure the collision involves the ball
		if (&result.object1 != &ball && &result.object2 != &ball) {
			return;
		}

		if (paddleWasTouching) {
			return;
		}

		paddleWasTouching = true;

		Vector2f velocity = ball.getVelocity();

		// Remember original speed
		float currentSpeed = sqrt(
			velocity.x * velocity.x +
			velocity.y * velocity.y
		);

		// Find where the ball hit the paddle
		float hitPosition = ball.getCenter().x - paddle.getCenter().x;

		// Only change direction when hitting the edges
		if (hitPosition < -60) {
			velocity.x -= 0.15f;
		}
		else if (hitPosition > 60) {
			velocity.x += 0.15f;
		}

		// Make sure the ball bounces upward
		velocity.y = -abs(velocity.y);

		// Preserve the original overall speed
		float newSpeed = sqrt(
			velocity.x * velocity.x +
			velocity.y * velocity.y
		);

		if (newSpeed > 0) {
			velocity.x = (velocity.x / newSpeed) * currentSpeed;
			velocity.y = (velocity.y / newSpeed) * currentSpeed;
		}

		ball.setVelocity(velocity);
		};


	// Detect when the ball collides with a brick
	ball.onCollision = [&ball, &bricks, &brickHitsRemaining, &brickDestroyed]
	(PhysicsBodyCollisionResult result) {

		PhysicsBody* otherBody = nullptr;

		// Identify the object that collided with the ball
		if (&result.object1 == &ball) {
			otherBody = &result.object2;
		}
		else if (&result.object2 == &ball) {
			otherBody = &result.object1;
		}

		// Check which brick was hit
		for (int i = 0; i < bricks.size(); i++) {

			if (otherBody == &bricks[i] && !brickDestroyed[i]) {

				if (brickHitsRemaining[i] > 0) {
					brickHitsRemaining[i]--;
				}

				// Change appearance if the brick still has hits remaining
				if (brickHitsRemaining[i] > 0) {
					bricks[i].setFillColor(Color(150, 150, 150));
				}

				break;
			}
		}
		};
	
	//Add font
	Font fnt;
	if (!fnt.loadFromFile("arial.ttf")) {
		cout << "Error loading font" << endl;
		exit(3);
	}

	Clock clock;
	Time lastTime(clock.getElapsedTime());

	
	while (true) {
		// calculate MS since last frame
		Time currentTime(clock.getElapsedTime());
		
		// Remove destroyed bricks and award points
		for (int i = 0; i < bricks.size(); i++) {

			if (brickHitsRemaining[i] <= 0 && !brickDestroyed[i]) {

				world.RemovePhysicsBody(bricks[i]);

				brickDestroyed[i] = true;

				score += brickPoints[i];

				// Increase ball speed when a brick is destroyed
				Vector2f velocity = ball.getVelocity();

				float currentSpeed = sqrt(
					velocity.x * velocity.x +
					velocity.y * velocity.y
				);

				float newSpeed = currentSpeed + ballSpeedIncrease;

				if (newSpeed > ballMaxSpeed) {
					newSpeed = ballMaxSpeed;
				}

				if (currentSpeed > 0) {
					ball.setVelocity(Vector2f(
						(velocity.x / currentSpeed) * newSpeed,
						(velocity.y / currentSpeed) * newSpeed
					));
				}
			}
		}



		Time deltaTime(currentTime - lastTime);
		int deltaTimeMS(deltaTime.asMilliseconds());
		if (deltaTimeMS > 0) {
			Vector2f newPos(paddle.getCenter());
			if (Keyboard::isKeyPressed(Keyboard::Left)) {
				newPos.x -= (paddleSpeed * deltaTimeMS);
			}
			if (Keyboard::isKeyPressed(Keyboard::Right)) {
				newPos.x += (paddleSpeed * deltaTimeMS);
			}
			if (newPos.x < 90) {
				newPos.x = 90;
			}
			if (newPos.x > 1280) {
				newPos.x = 1280;
			}
			paddle.setCenter(newPos);

			if (ballWaiting && Keyboard::isKeyPressed(Keyboard::Space)) {
				ballWaiting = false;
				ball.setVelocity(Vector2f(ballStartSpeed, -ballStartSpeed));
			}

			int remaining = deltaTimeMS;
			const int maxStep = 8;           // 8 ms -> ~7.2 px max at 0.9 px/ms
			while (remaining > 0) {
				int step = std::min(remaining, maxStep);
				world.UpdatePhysics(step);

				remaining -= step;
			}

			// Allow another paddle collision after the ball separates
			if (!ball.collideWith(paddle).hasCollided) {
				paddleWasTouching = false;
			}
			lastTime = currentTime;
		}

		//draw all objects
		window.clear(Color(0, 0, 0));
		window.draw(ball);
		window.draw(floor);
		window.draw(leftWall);
		window.draw(rightWall);
		window.draw(ceiling);
		for (int i = 0; i < bricks.size(); i++) {
			if (!brickDestroyed[i]) {
				window.draw(bricks[i]);
			}
		}
		window.draw(paddle);
	
		//set score in top left corner
		Text scoreText;
		scoreText.setString(to_string(score));
		scoreText.setFont(fnt);
		scoreText.setPosition(40, 20);
		window.draw(scoreText);
		//set lives in top right corner
		Text livesText;
		livesText.setString("Lives: " + to_string(lives));
		livesText.setFont(fnt);
		livesText.setPosition(1200, 20);
		window.draw(livesText);

		window.display();

		//Game over 
		Text gameOverText;
		gameOverText.setString("Game Over");
		gameOverText.setFont(fnt);
		gameOverText.setPosition(600, 500);
		window.draw(gameOverText);

		//game over when lives = 0
		if (lives <= 0) {
			window.clear(Color(0, 0, 0));
			window.draw(gameOverText);
			window.display();
			
			return 0;
		}
	}

}