# Bullet -> box3d migration notes

Bullet is referenced in these engine files:
  Source/Physics/bulletworld.{cpp,h} (2065 lines), bulletobject.{cpp,h} (593), bulletcollision.{cpp,h} (269)
  Source/Internal/collisiondetection.{cpp,h} (engine's own maths, no Bullet types in header)
  Source/Scripting/angelscript/ascollisions.cpp  (AS API: sphere casts, ray casts, collisions)
  Source/Main/scenegraph.cpp, engine.cpp, Source/Editors/map_editor.cpp, Source/Graphics/csg.cpp,
  detailobjectsurface.cpp, dynamiclightcollection.cpp, flares.cpp, lightprobecollection.cpp,
  particles.cpp, skeleton.{cpp,h}, Source/Objects/{cameraobject,envobject,hotspot,itemobject,riggedobject,terrainobject}.cpp,
  Source/Asset/Asset/{particletype,skeletonasset}.cpp, Source/Sound/sound.cpp

Bullet types used include: btDiscreteDynamicsWorld, btDefaultCollisionConfiguration, btDbvtBroadphase,
btSequentialImpulseConstraintSolver, btRigidBody, btBoxShape, btSphereShape, btCapsuleShape, btCylinderShape,
btCompoundShape, btConvexHullShape, btBvhTriangleMeshShape, btGImpactMeshShape, btScaledBvhTriangleMeshShape,
btSoftBody, btGeneric6DofConstraint, btHingeConstraint, btPoint2PointConstraint, btRaycastCallback,
btCollisionWorld, btPersistentManifold, btBulletWorldImporter, btDefaultSerializer.

Plan: introduce Source/Physics/box3dshim.h mapping the used Bullet surface onto box3d (b3WorldId, b3BodyId,
b3ShapeId, b3CreateBody/CreateShape, b3World_Step, casts) where semantics allow (no softbody, no GImpact,
no serialization), and rewrite the Physics layer (bulletworld/bulletobject/bulletcollision) as a new
box3dworld/box3dobject layer. Decide per-file once compile errors are known.

Status: TODO
