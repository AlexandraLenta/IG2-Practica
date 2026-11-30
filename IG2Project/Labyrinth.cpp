#include "Labyrinth.h"
#include "WallBlock.h"
#include "EmptyBlock.h"
#include "IG2Project.h"
#include "InvisibleBlock.h"
#include "BreakableBlock.h"
#include "FakeBlock.h"
#include "SpecialVillain.h"
#include "SimpleVillain.h"
#include "GameInfoOverlay.h"
#include "Bomb.h"
#include "OgreParticleSystem.h"

Labyrinth::Labyrinth() : IG2Object() {
}

Labyrinth::Labyrinth(Vector3 initPos, SceneNode* node, SceneManager* sceneMng, int rows, int cols, std::string wallMaterial, std::istream& input, IG2Project* ig2) : IG2Object(initPos, node, sceneMng), _ig2(ig2), _numRows(rows), _numCols(cols), _wallMaterial(wallMaterial), _inactiveBombs(MAX_BOMBS) {
	createLabyrinth(input, ig2);
}

Labyrinth::~Labyrinth() {
	for (auto a : _blocks)
		for (auto* b : a) 
			delete b;

	_blocks.clear();

	for (auto c : _characters) {
		delete c;
	}

	_characters.clear();

	for (int i = 0; i < _smokeParticleSystems.size(); i++) {
		if (_smokeParticleSystems[i])
			mSM->destroyParticleSystem(SMOKE_NAME + std::to_string(i));
	}

	for (auto* b : _inactiveBombs) delete b;
	for (auto* b : _activeBombs)   delete b;
	_inactiveBombs.clear();
	_activeBombs.clear();
}

Character* Labyrinth::getPlayer() const {
	return _player;
}

void Labyrinth::createLight(std::string type) {
	_light = mSM->createLight("labyrinthLight");
	_light->setDiffuseColour(0.75, 0.75, 0.75);

	_lightNode = _player->createChildSceneNode();
	_lightNode->attachObject(_light);

	if (type == POINT_LIGHT) {
		_light->setType(Light::LightTypes::LT_POINT);
		_lightNode->setDirection(Ogre::Vector3(0, -1, 0));
		_lightNode->setPosition(_lightNode->getPosition().x, POINT_LIGHT_HEIGHT, _lightNode->getPosition().z);
		_light->setAttenuation(LIGHT_RANGE, 1.0f, 0.0f, 0.00001f);
	}
	else if (type == SPOT_LIGHT) {
		_light->setType(Light::LightTypes::LT_SPOTLIGHT);
		_lightNode->setDirection(Ogre::Vector3(0, -1, 0));
		_lightNode->setPosition(_lightNode->getPosition().x, SPOT_LIGHT_HEIGHT, _lightNode->getPosition().z);
		_light->setSpotlightRange(Degree(25), Degree(45), 1.0f); // inner, outer, falloff
		_light->setAttenuation(SPOT_LIGHT_HEIGHT * 3, 1.0f, 0.0f, 0.0f);
	}
	else {
		_light->setType(Light::LightTypes::LT_DIRECTIONAL);
		_lightNode->setDirection(Ogre::Vector3(0, -1, -1));
	}
}

void Labyrinth::createLabyrinth(std::istream& input, IG2Project* ig2) {
	_smokeParticleSystems = std::vector<ParticleSystem*>(_numRows * _numCols);

	int iRow = 0, iCol = 0;
	char cell;

	std::string lightType;
	input >> lightType;

	_blocks = std::vector<std::vector<Block*>>(_numRows, std::vector<Block*>(_numCols));

	Vector3 absoluteStartingPos = { -(float)(_numCols * BLOCK_SIZE) / 2.f, BLOCK_SIZE / 2.f, -(float)(_numRows * BLOCK_SIZE) / 2.f };
	_labyrinthOrigin = getPosition() + absoluteStartingPos;
	Vector3 nextPos = _labyrinthOrigin;

	while (iRow < _numRows) {
		iCol = 0;
		while (iCol < _numCols) {
			input >> cell;

			Block* block = nullptr;

			if (cell == WALL_BLOCK) {
				block = createBlock(nextPos, WALL);
			}
			else if (cell == EMPTY_BLOCK) {
				block = createBlock(nextPos, EMPTY);

				int index = iRow * _numCols + iCol;
				_smokeParticleSystems[index] = createSmokeSystem(index, nextPos);
			}
			else if (cell == INVISIBLE_BLOCK) {
				block = createBlock(nextPos, INVISIBLE);
			}
			else if (cell == FAKE_BLOCK) {
				block = createBlock(nextPos, FAKE);

				int index = iRow * _numCols + iCol;
				_smokeParticleSystems[index] = createSmokeSystem(index, nextPos);
			}
			else if (cell == BREAKABLE_BLOCK) {
				block = createBlock(nextPos, BREAKABLE);

				int index = iRow * _numCols + iCol;
				_smokeParticleSystems[index] = createSmokeSystem(index, nextPos);
			}
			else if (cell == HERO) {
				block = createBlock(nextPos, EMPTY); // donde esta el jugador solo puede haber un bloque vacio

				Vector3 pos = _labyrinthOrigin;
				pos.x += iCol * BLOCK_SIZE;
				pos.z += iRow * BLOCK_SIZE;

				_player = ig2->createPlayer(pos);
				_player->setLabyrinth(this);

				_characters.push_back(_player);
				createLight(lightType);
				
				int index = iRow * _numCols + iCol;
				_smokeParticleSystems[index] = createSmokeSystem(index, nextPos);
			}
			else if (cell == VILLAIN_NORMAL) {
				block = createBlock(nextPos, EMPTY); // donde esta el jugador solo puede haber un bloque vacio

				Vector3 villainPos = _labyrinthOrigin;
				villainPos.x += iCol * BLOCK_SIZE;
				villainPos.z += iRow * BLOCK_SIZE;

				Character* villain = new SimpleVillain(villainPos, createChildSceneNode(), mSM);
				villain->setLabyrinth(this);
				_characters.push_back(villain);

				int index = iRow * _numCols + iCol;
				_smokeParticleSystems[index] = createSmokeSystem(index, nextPos);
			}
			else if (cell == VILLAIN_SPECIAL) {
				block = createBlock(nextPos, EMPTY); // donde esta el jugador solo puede haber un bloque vacio

				Vector3 villainPos = _labyrinthOrigin;
				villainPos.x += iCol * BLOCK_SIZE;
				villainPos.z += iRow * BLOCK_SIZE;

				SpecialVillain* villain = new SpecialVillain(villainPos, createChildSceneNode(), mSM);
				villain->setMovementType(SpecialVillain::MovementType::BFS);
				villain->setLabyrinth(this);

				_characters.push_back(villain);

				int index = iRow * _numCols + iCol;
				_smokeParticleSystems[index] = createSmokeSystem(index, nextPos);
			}

			_blocks[iRow][iCol] = block;

			iCol++;
			nextPos.x += BLOCK_SIZE;
		}
		iRow++;
		nextPos.z += BLOCK_SIZE;
		nextPos.x = _labyrinthOrigin.x;
	}

	for (int i = 0; i < MAX_BOMBS; i++) {
		_inactiveBombs[i] = new Bomb(Vector3{0, 0, 0}, createChildSceneNode(), mSM, i, BOMB_EXPLOSION_TIME);
		_inactiveBombs[i]->setPosition({ 0, _inactiveBombs[i]->calculateBoxSize().y, 0 });
		_inactiveBombs[i]->setVisible(false);
		_inactiveBombs[i]->setExplodeCallback([this, i]() { onBombExplosion(); });
	}
}

Block* Labyrinth::createBlock(Vector3 pos, BlockType type) {
	SceneNode* block = createChildSceneNode();
	Block* blockObj = nullptr;

	switch (type) {
	case WALL:
		blockObj = new WallBlock(pos, block, mSM);
		break;
	case EMPTY:
		blockObj = new EmptyBlock(pos, block, mSM);
		break;
	case INVISIBLE:
		blockObj = new InvisibleBlock(pos, block, mSM);
		break;
	case FAKE:
		blockObj = new FakeBlock(pos, block, mSM);
		break;
	case BREAKABLE:
		blockObj = new BreakableBlock(pos, block, mSM);
		break;
	}
	
	if (blockObj->hasEntity()) {
		blockObj->setScale(getCubeResizeScale(blockObj));
		blockObj->setMaterialName(_wallMaterial);
	}

	return blockObj;
}

ParticleSystem* Labyrinth::createSmokeSystem(int idx, Vector3 pos) {
	Ogre::SceneNode* node = mNode->createChildSceneNode(pos);

	std::string sysName = SMOKE_NAME + std::to_string(idx);
	ParticleSystem* p = mSM->createParticleSystem(sysName, SMOKE_MATERIAL);
	p->setEmitting(false);

	node->attachObject(p);

	return p;
}

Vector3 Labyrinth::getCubeResizeScale(IG2Object* cube) {
	auto x = Labyrinth::BLOCK_SIZE / (float)cube->calculateBoxSize().x;
	auto y = Labyrinth::BLOCK_SIZE / (float)cube->calculateBoxSize().y;
	auto z = Labyrinth::BLOCK_SIZE / (float)cube->calculateBoxSize().z;

	return { x, y, z };
}

void Labyrinth::moveCharacter(Character* character, Real time) {
	Block* currBlock = getBlock(character->getPosition());

	Vector3 currDir = character->getGridOrientation();

	Vector3 newPos = currDir * character->getSpeed() * time + character->getPosition();

	Block* inFrontBlock = getBlock(character->getPosition() + currDir * BLOCK_SIZE);

	Real step = character->getSpeed() * time;

	Real before = (character->getPosition() - currBlock->getPosition()).dotProduct(currDir);
	Real after = before + step;

	if (character->is180Turn()) {
		character->rotateToNewDirection();
	}

	// if we reach or pass the center of the current block in this frame
	if (blockCenterReached(before, after)) {
		character->setPosition({ currBlock->getPosition().x, character->getPosition().y, currBlock->getPosition().z });

		Vector3 newDir = character->chooseDirection();

		Block* nextBlock = getBlock(character->getPosition() + newDir * BLOCK_SIZE);
		
		if (nextBlock != nullptr && nextBlock->canPassThrough()) {
			character->rotateToNewDirection();
			inFrontBlock = nextBlock;
		}

		if (inFrontBlock != nullptr && inFrontBlock->canPassThrough() && character->getSpeed() > 0) {
			character->moveCharacter(after / character->getSpeed());   // move leftover distance
		}
		// else: blocked, stay in block until next frame
		return;
	}

	character->moveCharacter(time); // not in center so just move
}

Block* Labyrinth::getBlock(Vector3 position) const {
	Vector3 relative = position - _labyrinthOrigin;

	int col = static_cast<int>(
		std::round(relative.x / BLOCK_SIZE)
		);

	int row = static_cast<int>(
		std::round(relative.z / BLOCK_SIZE)
		);

	if (row < 0 || row >= _numRows ||
		col < 0 || col >= _numCols) {
		return nullptr;
	}

	return _blocks[row][col];
}

Block* Labyrinth::getBlock(Vector2 position) const {
	auto p = getBlockRowColFromPos(position);
	if (p.first < 0) return nullptr;
	return _blocks[p.first][p.second];
}

bool Labyrinth::blockCenterReached(Real before, Real after) {
	return before <= 0 && after >= 0;
}

void Labyrinth::updateLabyrinth(Real time) {
	updateBlocks(time);

	moveCharacters(time);

	checkPlayerVillainsCollisions();

	updateBombs(time);
}

void Labyrinth::updateBombs(Real time) {
	auto bombs = _activeBombs;   // callbacks might modify _activeBombs, so we copy
	for (auto* b : bombs) {
		b->update(time);
	}
}

void Labyrinth::updateBlocks(Real time) {
	for (auto rows : _blocks) {
		for (auto* block : rows) {
			block->update(time);
		}
	}
}

void Labyrinth::moveCharacters(Real time) {
	for (auto* ch : _characters) {
		ch->update(time);
		moveCharacter(ch, time);
	}
}

void Labyrinth::checkPlayerVillainsCollisions() {
	for (auto* villain : _characters) {
		if (villain != _player) {
			if (_player->getAABB().intersects(villain->getAABB())) {
				_player->hurt();
				onPlayerHurt();
			}
		}
	}
}

void Labyrinth::onPlayerHurt() {
	if (_player->getLife() <= 0) {
		onPlayerDeath();
	}
	else {
		_player->setPosition(_player->getInitialPosition());

		if (_ig2)
			_ig2->updateInfo();
	}
}

void Labyrinth::onPlayerDeath() {
	if (_ig2)
		_ig2->endGame();
}

std::vector<std::vector<Block*>> Labyrinth::getBlocks() const {
	return _blocks;
}

std::pair<int, int> Labyrinth::getBlockRowColFromPos(Vector2 position) const {
	Vector2 relative = position - Vector2{ _labyrinthOrigin.x, _labyrinthOrigin.z };

	int col = static_cast<int>(
		std::round(relative.x / BLOCK_SIZE)
		);

	int row = static_cast<int>(
		std::round(relative.y / BLOCK_SIZE)
		);

	if (row < 0 || row >= _numRows ||
		col < 0 || col >= _numCols) {
		return { -1, -1 };
	}

	return { row, col };
}

std::pair<int, int> Labyrinth::getLabyrinthSize() {
	return { _numCols * BLOCK_SIZE, _numRows * BLOCK_SIZE };
}

void Labyrinth::activate() {
	_active = true;
	_player->setVisible(true);
	setVisible(true);

	for (auto& b : _inactiveBombs) {
		b->setVisible(false); // bombs must stay invisible
								// another solution would be to not have them be the children of the node
	}
}

void Labyrinth::setActive(bool a) {
	_active = a;
	_player->setVisible(a);
}

bool Labyrinth::getActive() {
	return _active;
}

void Labyrinth::placeBomb() {
	if (_inactiveBombs.empty())
		return;

	Bomb* b = _inactiveBombs.front();

	_inactiveBombs.erase(_inactiveBombs.begin());

	Vector3 blockPos = getBlock(_player->getPosition())->getPosition();

	b->setInitialPosition({blockPos.x, b->getPosition().y, blockPos.z});
	b->setPosition({ blockPos.x, b->getPosition().y, blockPos.z });

	b->initExplosion();

	_activeBombs.push_back(b);
}

void Labyrinth::onBombExplosion() {
	Bomb* b = _activeBombs.front(); // the first bomb in the list is the one placed longer ago

	_activeBombs.erase(_activeBombs.begin());

	_inactiveBombs.push_back(b);

	auto pos = getBlockRowColFromPos({ b->getPosition().x, b->getPosition().z });

	ParticleSystem* p = _smokeParticleSystems[pos.first * _numCols + pos.second];

	if (p)
		startSmoke(p);


	std::vector<std::pair<int, int>> affected;
	affected.push_back(pos);

	for (auto& dir : DIRECTIONS) {
		std::pair<int, int> newPos = pos;

		for (int i = 0; i < BOMB_BLOCK_REACH; i++) {
			newPos.first += dir.first;
			newPos.second += dir.second;

			if (newPos.first < 0 || newPos.first >= _numRows || newPos.second < 0 || newPos.second >= _numCols) {
				break;
			}

			ParticleSystem* p = _smokeParticleSystems[newPos.first * _numCols + newPos.second];
			
			// if there is no particle system in this direction, it doesn't keep extending
			if (!p)
				break;

			_blocks[newPos.first][newPos.second]->hit();

			startSmoke(p);
			affected.push_back(newPos);
		}
	}

	handleSmokeCollisions(affected);
}

void Labyrinth::startSmoke(ParticleSystem* p) {
	p->clear();
	p->setEmitting(true);
}

void Labyrinth::handleSmokeCollisions(const std::vector<std::pair<int, int>>& affected) {
	bool playerHit = false;

	for (auto it = _characters.begin(); it != _characters.end();) {
		Block* charBlock = getBlock((*it)->getPosition());

		bool inSmoke = false;

		for (auto& pos : affected) {
			if (_blocks[pos.first][pos.second] == charBlock) {
				inSmoke = true;
				break;
			}
		}

		if (inSmoke) {
			if (*it == _player) {
				playerHit = true;
			}
			else {
				delete* it;
				it = _characters.erase(it);
				continue;
			}
		}
		++it;
	}

	if (playerHit) {
		_player->hurt(); 
		onPlayerHurt();
	}
}