// #include "core/SettingManager.hpp"

// #include <Geode/modify/GJBaseGameLayer.hpp>

// #include <Geode/Geode.hpp>
// using namespace geode::prelude;

// // why this bug happens is a bit complicated because start position calculation is complicated
// // consider it supplemental reading: https://cdn.discordapp.com/attachments/562406045742268416/1445499499459117118/image.png?ex=693091d0&is=692f4050&hm=e5dd34f59c2bc9f74cfb04c77f9cfed71dac148f06027770f20f126fd64fec48&

// $bind_setting(g_fixFollow, "fix-startpos-follow");
// $bind_setting(g_fixCameraShader, "fix-startpos-camera-shader");

// class $modify(GJBaseGameLayer) {
//     struct Fields {
//         bool calculatingStartPos = false;
//     };

//     $override
//     void loadUpToPosition(float position, int order, int channel) {
//         resetSPTriggered();
//         resetSongTriggerValues();

//         CCPoint positionPoint = { position, 0.f };
//         float duration = timeForPos(positionPoint, order, channel, false, 0);
//         if (duration > 3600.f) duration = 3600.f;

//         constexpr float STEP_SIZE = 0.016666668f;

//         int totalSteps = ceilf(duration / STEP_SIZE) + 1;

//         CCPoint savedPlayerPos = m_player1->getPosition();
//         m_player1->setPosition({ 0.f, 0.f });

//         CCPoint prevPlayerPos = { 0.f, 0.f };
//         float elapsed = 0.f;
//         bool isLastStep = false;

//         bool useNormalStep = false;

//         while (elapsed < duration) {
//             float rawDt = timeToNextTrigger(elapsed, duration);
//             int numSteps = std::ceil(rawDt / STEP_SIZE);
//             float dt = numSteps * STEP_SIZE;

//             if (useNormalStep) {
//                 numSteps = 1;
//                 dt = STEP_SIZE;
//             }

//             if (elapsed + dt > duration) {
//                 dt = duration - elapsed;
//                 isLastStep = true;
//             }

//             useNormalStep = !useNormalStep;

//             // int elapsedSteps = ceilf(elapsed / STEP_SIZE);
//             // log::info("step {}/{} ({}s)", elapsedSteps, totalSteps, dt);

//             elapsed += dt;

//             m_gameState.m_totalTime += dt;
//             m_gameState.m_levelTime += dt;

//             CCPoint currentPos = posForTime(elapsed);
//             CCPoint playerPos = m_player1->getPosition();

//             float deltaX = currentPos.x - playerPos.x;
//             float deltaY = currentPos.y - playerPos.y;

//             m_player1->setPosition(currentPos);
//             prevPlayerPos = currentPos;

//             m_effectManager->updateEffects(dt);
//             m_effectManager->preCollisionCheck();

//             m_spawnTuples.clear();

//             m_effectManager->updateSpawnTriggers(dt);

//             m_spawnTuples.clear();

//             m_effectManager->m_unk780 = deltaX;
//             m_effectManager->m_unk784 = deltaY;
//             m_effectManager->m_unk788 = deltaX;
//             m_effectManager->m_unk78C = deltaY;

//             m_effectManager->updateTimers(dt, 1.f);

//             m_effectManager->prepareMoveActions(dt, false);

//             processMoveActionsStep(dt, isLastStep);

//             m_effectManager->postMoveActions();
//             updateCollisionBlocks();
//             checkSpawnObjects();

//             m_gameState.m_currentChannel = m_gameState.m_rotateChannel;

//             checkSpawnObjects();

//             m_effectManager->postCollisionCheck();
//             m_effectManager->processColors();

//             if (g_fixCameraShader) {
//                 m_gameState.updateTweenActions(dt);
//                 m_shaderLayer->m_state.updateTweenActions(dt);
//             }
//         }

//         m_player1->m_maybeReverseSpeed = 0.f;
//         m_player1->m_maybeReverseAcceleration = 0.f;
//         m_player1->m_yVelocity = 0.f;

//         m_player1->enablePlayerControls();
//         m_player2->enablePlayerControls();

//         m_effectManager->m_unk780 = 0.f;
//         m_effectManager->m_unk784 = 0.f;
//         m_effectManager->m_unk788 = 0.f;
//         m_effectManager->m_unk78C = 0.f;

//         m_player1->setPosition(savedPlayerPos);
//     }

//     float timeToNextTrigger(float elapsed, float duration) {
//         CCArray* objects = getActiveOrderSpawnObjects();

//         int channel = m_gameState.m_currentChannel;
//         int idx = m_gameState.m_spawnChannelRelated0[channel];

//         if (objects->count() <= idx) return duration - elapsed;

//         auto object = static_cast<EffectGameObject*>(objects->objectAtIndex(idx));

//         if (object->m_isTouchTriggered) return 0;

//         float nextTriggerTime = timeForPos(object->m_speedStart, 0, 0, false, 0);
//         // return nextTriggerTime - elapsed;

//         float next = nextTriggerTime - elapsed;

//         // auto& followNodes = m_effectManager->m_unkVector6d8;
//         auto& followNodes = m_effectManager->m_unkVector6c0;

//         double max = ranges::max<double>(followNodes, [&](CCMoveCNode* node) {
//             return node->m_groupObject->m_duration - node->m_groupObject->m_deltaTime;
//         });

//         return std::min(next, static_cast<float>(max));
//     }

//     $override
//     void moveObjects(CCArray* objects, double dx, double dy, bool lockPlayerY) {
//         if (!m_fields->calculatingStartPos || !g_fixFollow) {
//             GJBaseGameLayer::moveObjects(objects, dx, dy, lockPlayerY);
//             return;
//         }

//         for (const auto& object : CCArrayExt<GameObject*>(objects)) {
//             object->m_lastPosition.x = object->m_positionX;
//             object->m_lastPosition.y = object->m_positionY;
//         }

//         GJBaseGameLayer::moveObjects(objects, dx, dy, lockPlayerY);
//     }

//     $override
//     void claimRotationAction(
//         int targetID, int centerID, float& rotation, float& offset, bool ignoreStaticGroups, bool unused
//     ) {
//         if (!m_fields->calculatingStartPos || !g_fixFollow) {
//             GJBaseGameLayer::claimRotationAction(targetID, centerID, rotation, offset, ignoreStaticGroups, unused);
//             return;
//         }

//         auto objects = getGroup(targetID);
//         for (const auto& object : CCArrayExt<GameObject*>(objects)) {
//             object->m_lastPosition.x = object->m_positionX;
//             object->m_lastPosition.y = object->m_positionY;
//         }

//         GJBaseGameLayer::claimRotationAction(targetID, centerID, rotation, offset, ignoreStaticGroups, unused);
//     }

//     bool shouldExitHackedLevel() {
//         return false; // PLEASE REMOVE
//     }

//     $override
//     void processMoveActionsStep(float dt, bool visibleFrame) {
//         m_unked0 = 0;
//         m_disabledObjectsCount = 0;
//         m_unked8 = 0;
//         m_areaObjectsCount = 0;

//         for (auto& action : m_gameState.m_dynamicMoveActions) {
//             int groupID = action.m_gameObject1->m_targetGroupID;

//             CCMoveCNode* node = m_effectManager->tryGetMoveCommandNode(groupID);
//             if (!node) continue;

//             node->m_unk0d1 = true;
//         }

//         processDynamicObjectActions(1, dt);
//         processTransformActions(visibleFrame);
//         processRotationActions();
//         processDynamicObjectActions(0, dt);
//         processMoveActions();
//         processPlayerFollowActions(dt);
//         processAdvancedFollowActions(dt);
//         processFollowActions();
//         processAreaActions(dt, visibleFrame);

//         if (!m_isEditor || m_disabledObjectsCount <= 0) return;

//         for (int i = 0; i < m_disabledObjectsCount; i++) {
//             GameObject* object = m_disabledObjects[i];
//             object->quickUpdatePosition();
//         }
//     }
// };
