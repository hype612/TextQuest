// MI-használat: ez a fájl Claude Code segítségével készült.
// A hallgató felülvizsgálta és átdolgozta; sorszintű elkülönítés nem lehetséges. Lásd: szakdolgozat 3.13.
#ifndef TQ_TEST_ARCHETYPES_H
#define TQ_TEST_ARCHETYPES_H

// The enemy archetypes of TextQuestCore::TextQuestCore, with the tiny fixture
// textures instead of the real ones. The fixture directories carry the same
// names as the real ones (FeralGhoul, Cyberdemon) but hold only placeholder
// digit textures made for the tests. Shared by the tests that build scenes.
#include "GameSpecific/Game/EnemyArchetype.h"
#include "GameSpecific/Game/SceneBuilder.h"

inline constexpr const char *textureRoot = "tests/fixtures/Textures/";
inline constexpr int ghoulHp = 100;
inline constexpr int demonHp = 500;

inline EnemyArchetype ghoulArchetype(const SceneBuilder &builder) {
  return EnemyArchetype{builder.loadTextureVec("FeralGhoul"), ghoulHp, 10.f, 0.2f,
                        0.2f, 180.f, 8.f, 3.f, 3.f, 1.f, 0.8f, 0.3f, 15};
}

inline EnemyArchetype demonArchetype(const SceneBuilder &builder) {
  return EnemyArchetype{builder.loadTextureVec("Cyberdemon"), demonHp, 25.f, 0.35f,
                        0.35f, 180.f, 12.f, 2.5f, 3.f, 0.7f, 0.5f, 0.15f, 50};
}

inline void registerTestArchetypes(SceneBuilder &builder) {
  builder.registerEnemyArchetype("ghoul", ghoulArchetype(builder));
  builder.registerEnemyArchetype("demon", demonArchetype(builder));
}

#endif // TQ_TEST_ARCHETYPES_H
