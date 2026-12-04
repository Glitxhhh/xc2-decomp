#include <math.h>

#include "idcoli/idcoli_util_coli.h"
#include "mm_math/mm_vec3.h"
#include "types.h"

namespace idcoli {

bool IDColiUtilColiResult::isSphereSphere(IDColiResult &result, const IDColiInput &input, const void *data) {
  const CLSphereWork *sphere = static_cast<const CLSphereWork *>(data);
  f32 x = input.sphere.unknown00.x - sphere->unknown00.x;
  f32 y = input.sphere.unknown00.y - sphere->unknown00.y;
  f32 z = input.sphere.unknown00.z - sphere->unknown00.z;
  f32 range = input.sphere.unknown10 + sphere->unknown10;
  f32 lengthSq = x * x + y * y + z * z;
  if (lengthSq > range * range) {
    return false;
  }

  IDColiCallArg arg;
  f32 distance;
  if (lengthSq <= 0.000001f) {
    arg.unknown10 = mm::Vec3(0.0f, 0.0f, 1.0f);
    arg.unknown00 = arg.unknown10 * (sphere->unknown10 * 0.5f);
    distance = 0.0f;
  } else {
    f32 length = sqrtf(lengthSq);
    // The contact block below is repeated in isSphereSphere, isSphereCapsule, isCapsuleSphere and isCapsuleCapsule, as in the game (ruling 8). Three
    // forms of a file-local helper holding it (arg, normal, lengthSq, radius, other radius; 2026-12-04) were measured on isSphereSphere against the
    // game's 93 instructions: scalars by value 83 (the radii are loaded before the branch), a by-value normal 83, radii as `const f32 &` 90. Every
    // helper form merges the two arms into one fcsel (the radius loads are speculated), where the game keeps two arms and loads the radius after the
    // stores to arg.
    // The reciprocal is taken before the normal is copied into arg.unknown10 and scaled in place, so the loads inside operator*= are forwarded from
    // the copy (x * inverse, as the game) and the stores interleave with the products.
    f32 inverse = 1.0f / length;
    arg.unknown10 = mm::Vec3(x, y, z);
    arg.unknown10 *= inverse;
    // The contact point is the normal scaled by its distance from the center of the tested object: the radius of that object when the centers are further
    // apart, otherwise length less 0.4 times the other radius. The products put the
    // scalar first (the loads of arg.unknown10 rank after the scalar in the radius branch, and the y and z products are shared by both branches).
    if (length > sphere->unknown10) {
      arg.unknown00 = mm::Vec3(sphere->unknown10 * arg.unknown10.x, sphere->unknown10 * arg.unknown10.y, sphere->unknown10 * arg.unknown10.z);
    } else {
      f32 scale = length + input.sphere.unknown10 * -0.4f;
      arg.unknown00 = mm::Vec3(scale * arg.unknown10.x, scale * arg.unknown10.y, scale * arg.unknown10.z);
    }
    distance = length - input.sphere.unknown10;
  }
  arg.unknown00 += sphere->unknown00;
  setStockParms(result, arg, distance, false);
  return true;
}

bool IDColiUtilColiResult::isSphereBox(IDColiResult &result, const IDColiInput &input, const void *data) {
  const CLBoxWork *box = static_cast<const CLBoxWork *>(data);
  const CLSphereWork &sphere = input.sphere;
  if (box->unknown80.x + sphere.unknown10 < sphere.unknown00.x || box->unknown90.x - sphere.unknown10 > sphere.unknown00.x) {
    return false;
  }
  if (box->unknown80.z + sphere.unknown10 < sphere.unknown00.z || box->unknown90.z - sphere.unknown10 > sphere.unknown00.z) {
    return false;
  }
  if (box->unknown80.y + sphere.unknown10 < sphere.unknown00.y || box->unknown90.y - sphere.unknown10 > sphere.unknown00.y) {
    return false;
  }

  mm::Vec3 delta = sphere.unknown00 - box->unknown60;
  mm::Vec3 local(delta.x * box->unknown30.x + delta.y * box->unknown30.y + delta.z * box->unknown30.z,
                 delta.x * box->unknown40.x + delta.y * box->unknown40.y + delta.z * box->unknown40.z,
                 delta.x * box->unknown50.x + delta.y * box->unknown50.y + delta.z * box->unknown50.z);
  mm::Vec3 near;
  s32 count = calcNearBoxPoint(near, box, local);
  f32 distance = sphere.unknown10 * box->unknowna4;
  mm::Vec3 normal;
  if (count == 3) {
    // distance is both the output and the radius argument: the game holds it in one register (s8, set at 0x71008d7af4 and
    // overwritten at 0x71008d7b98 by the inlined calcBoxInPoint), the same one that the other branch reduces by `length`.
    calcBoxInPoint(normal, distance, box, local, distance);
  } else {
    normal.x = local.x - near.x;
    normal.y = local.y - near.y;
    normal.z = local.z - near.z;
    f32 lengthSq = normal.x * normal.x + normal.y * normal.y + normal.z * normal.z;
    if (distance * distance < lengthSq) {
      return false;
    }
    if (lengthSq > 0.000001f) {
      f32 length = sqrtf(lengthSq);
      normal *= 1.0f / length;
      distance -= length;
    } else {
      normal = mm::Vec3(0.0f, 0.0f, 1.0f);
    }
  }
  setStockBox(result, box, normal, distance, sphere.unknown00, sphere.unknown10, false);
  return true;
}

s32 IDColiUtilColiResult::calcNearBoxPoint(mm::Vec3 &near, const CLBoxWork *box, const mm::Vec3 &point) {
  const f32 *halfSize = &box->unknown70.x;
  const f32 *value = &point.x;
  f32 *nearValue = &near.x;
  s32 count = 0;
  for (s32 i = 0; i < 3; i++) {
    if (halfSize[i] < value[i]) {
      nearValue[i] = halfSize[i];
    } else if (value[i] < -halfSize[i]) {
      nearValue[i] = -halfSize[i];
    } else {
      nearValue[i] = value[i];
      count++;
    }
  }
  return count;
}

void IDColiUtilColiResult::calcBoxInPoint(mm::Vec3 &normal, f32 &distance, const CLBoxWork *box, const mm::Vec3 &point, f32 radius) {
  const f32 *halfSize = &box->unknown70.x;
  const f32 *value = &point.x;
  f32 minDepth = 100000.0f;
  f32 sign = 1.0f;
  s32 index = 0;
  for (s32 i = 0; i < 3; i++) {
    f32 depth = halfSize[i] + (value[i] < 0.0f ? value[i] : -value[i]);
    if (minDepth > depth) {
      minDepth = depth;
      sign = value[i] < 0.0f ? -1.0f : 1.0f;
      index = i;
    }
  }
  normal = mm::Vec3(0.0f, 0.0f, 0.0f);
  (&normal.x)[index] = sign;
  distance = radius * 0.9f;
}

bool IDColiUtilColiResult::calcNearInBoxPoint(mm::Vec3 &near, const CLBoxWork *box, const mm::Vec3 &point, f32 range, f32 radius) {
  f32 margin = radius * 0.75f;
  const f32 *halfSize = &box->unknown70.x;
  const f32 *value = &point.x;
  f32 *nearValue = &near.x;
  for (s32 i = 0; i < 3; i++) {
    if (halfSize[i] + range < value[i] || -halfSize[i] - range > value[i]) {
      return false;
    }
    if (value[i] < 0.0f) {
      if (value[i] < -halfSize[i]) {
        nearValue[i] = value[i] - margin;
      } else {
        nearValue[i] = -halfSize[i];
      }
    } else if (halfSize[i] < value[i]) {
      nearValue[i] = value[i] + margin;
    } else {
      nearValue[i] = halfSize[i];
    }
  }
  return true;
}

bool IDColiUtilColiResult::isSphereCapsule(IDColiResult &result, const IDColiInput &input, const void *data) {
  const CLCapsuleWork *capsule = static_cast<const CLCapsuleWork *>(data);
  const CLSphereWork &sphere = input.sphere;
  if (capsule->unknown30.x + sphere.unknown10 < sphere.unknown00.x || capsule->unknown40.x - sphere.unknown10 > sphere.unknown00.x) {
    return false;
  }
  if (capsule->unknown30.z + sphere.unknown10 < sphere.unknown00.z || capsule->unknown40.z - sphere.unknown10 > sphere.unknown00.z) {
    return false;
  }
  if (capsule->unknown30.y + sphere.unknown10 < sphere.unknown00.y || capsule->unknown40.y - sphere.unknown10 > sphere.unknown00.y) {
    return false;
  }

  mm::Vec3 delta = sphere.unknown00 - capsule->unknown00;
  f32 rate = (delta.x * capsule->unknown20.x + delta.y * capsule->unknown20.y + delta.z * capsule->unknown20.z) * capsule->unknown58;
  if (rate < 0.0f) {
    rate = 0.0f;
  }
  if (rate > 1.0f) {
    rate = 1.0f;
  }
  mm::Vec3 offset = capsule->unknown20 * rate;
  mm::Vec3 normal = delta - offset;
  f32 range = sphere.unknown10 + capsule->unknown50;
  f32 lengthSq = normal.x * normal.x + normal.y * normal.y + normal.z * normal.z;
  if (lengthSq > range * range) {
    return false;
  }

  IDColiCallArg arg;
  f32 distance;
  if (lengthSq <= 0.000001f) {
    arg.unknown10 = mm::Vec3(0.0f, 0.0f, 1.0f);
    arg.unknown00 = arg.unknown10 * (capsule->unknown50 * 0.5f);
    distance = 0.0f;
  } else {
    // Contact block as in isSphereSphere (ruling 8, helper forms measured there).
    f32 length = sqrtf(lengthSq);
    f32 inverse = 1.0f / length;
    arg.unknown10 = normal;
    arg.unknown10 *= inverse;
    if (length > capsule->unknown50) {
      arg.unknown00 = mm::Vec3(capsule->unknown50 * arg.unknown10.x, capsule->unknown50 * arg.unknown10.y, capsule->unknown50 * arg.unknown10.z);
    } else {
      f32 scale = length + sphere.unknown10 * -0.4f;
      arg.unknown00 = mm::Vec3(scale * arg.unknown10.x, scale * arg.unknown10.y, scale * arg.unknown10.z);
    }
    distance = length - sphere.unknown10;
  }
  arg.unknown00 += offset;
  arg.unknown00 += capsule->unknown00;
  setStockParms(result, arg, distance, false);
  return true;
}

bool IDColiUtilColiResult::isSpherePoli(IDColiResult &result, const IDColiInput &input, const void *data) { return false; }

bool IDColiUtilColiResult::isCapsuleSphere(IDColiResult &result, const IDColiInput &input, const void *data) {
  const CLSphereWork *sphere = static_cast<const CLSphereWork *>(data);
  const CLCapsuleWork &capsule = input.capsule;
  if (capsule.unknown30.x + sphere->unknown10 < sphere->unknown00.x || capsule.unknown40.x - sphere->unknown10 > sphere->unknown00.x) {
    return false;
  }
  if (capsule.unknown30.z + sphere->unknown10 < sphere->unknown00.z || capsule.unknown40.z - sphere->unknown10 > sphere->unknown00.z) {
    return false;
  }
  if (capsule.unknown30.y + sphere->unknown10 < sphere->unknown00.y || capsule.unknown40.y - sphere->unknown10 > sphere->unknown00.y) {
    return false;
  }

  mm::Vec3 delta = sphere->unknown00 - capsule.unknown00;
  f32 rate = (delta.x * capsule.unknown20.x + delta.y * capsule.unknown20.y + delta.z * capsule.unknown20.z) * capsule.unknown58;
  if (rate < 0.0f) {
    rate = 0.0f;
  }
  if (rate > 1.0f) {
    rate = 1.0f;
  }
  mm::Vec3 normal = capsule.unknown20 * rate - delta;
  f32 range = sphere->unknown10 + capsule.unknown50;
  f32 lengthSq = normal.x * normal.x + normal.y * normal.y + normal.z * normal.z;
  if (lengthSq > range * range) {
    return false;
  }

  IDColiCallArg arg;
  f32 distance;
  if (lengthSq <= 0.000001f) {
    arg.unknown10 = mm::Vec3(0.0f, 0.0f, 1.0f);
    arg.unknown00 = arg.unknown10 * (sphere->unknown10 * 0.5f);
    distance = 0.0f;
  } else {
    // Contact block as in isSphereSphere (ruling 8, helper forms measured there).
    f32 length = sqrtf(lengthSq);
    f32 inverse = 1.0f / length;
    arg.unknown10 = normal;
    arg.unknown10 *= inverse;
    if (length > sphere->unknown10) {
      arg.unknown00 = mm::Vec3(sphere->unknown10 * arg.unknown10.x, sphere->unknown10 * arg.unknown10.y, sphere->unknown10 * arg.unknown10.z);
    } else {
      f32 scale = length + capsule.unknown50 * -0.4f;
      arg.unknown00 = mm::Vec3(scale * arg.unknown10.x, scale * arg.unknown10.y, scale * arg.unknown10.z);
    }
    distance = length - capsule.unknown50;
  }
  arg.unknown00 += sphere->unknown00;
  setStockParms(result, arg, distance, false);
  return true;
}

bool IDColiUtilColiResult::isCapsuleCapsule(IDColiResult &result, const IDColiInput &input, const void *data) {
  const CLCapsuleWork *capsule = static_cast<const CLCapsuleWork *>(data);
  if (input.capsule.unknown30.x < capsule->unknown40.x || input.capsule.unknown40.x > capsule->unknown30.x) {
    return false;
  }
  if (input.capsule.unknown30.z < capsule->unknown40.z || input.capsule.unknown40.z > capsule->unknown30.z) {
    return false;
  }
  if (input.capsule.unknown30.y < capsule->unknown40.y || input.capsule.unknown40.y > capsule->unknown30.y) {
    return false;
  }

  mm::Vec3 near1;
  mm::Vec3 near2;
  IDColiUtilMath::getNearLineToLine(near1, near2, input.capsule.unknown00, input.capsule.unknown10, capsule->unknown00, capsule->unknown10);
  mm::Vec3 delta = near1 - near2;
  f32 range = input.capsule.unknown50 + capsule->unknown50;
  f32 lengthSq = delta.x * delta.x + delta.y * delta.y + delta.z * delta.z;
  if (lengthSq > range * range) {
    return false;
  }

  IDColiCallArg arg;
  f32 distance;
  if (lengthSq <= 0.000001f) {
    arg.unknown10 = mm::Vec3(0.0f, 0.0f, 1.0f);
    arg.unknown00 = arg.unknown10 * (capsule->unknown50 * 0.5f);
    distance = 0.0f;
  } else {
    // Contact block as in isSphereSphere (ruling 8, helper forms measured there).
    f32 length = sqrtf(lengthSq);
    f32 inverse = 1.0f / length;
    arg.unknown10 = delta;
    arg.unknown10 *= inverse;
    if (length > capsule->unknown50) {
      arg.unknown00 = mm::Vec3(capsule->unknown50 * arg.unknown10.x, capsule->unknown50 * arg.unknown10.y, capsule->unknown50 * arg.unknown10.z);
    } else {
      f32 scale = length + input.capsule.unknown50 * -0.4f;
      arg.unknown00 = mm::Vec3(scale * arg.unknown10.x, scale * arg.unknown10.y, scale * arg.unknown10.z);
    }
    distance = length - input.capsule.unknown50;
  }
  arg.unknown00 += near2;
  setStockParms(result, arg, distance, false);
  return true;
}

bool IDColiUtilColiResult::isCapsulePoli(IDColiResult &result, const IDColiInput &input, const void *data) { return false; }

bool IDColiUtilColiResult::isPartsLineSphere(IDColiResult &result, const CLLineWork *line, const void *data, bool isBack) {
  const CLSphereWork *sphere = static_cast<const CLSphereWork *>(data);
  f32 x = line->unknown00.x - sphere->unknown00.x;
  f32 y = line->unknown00.y - sphere->unknown00.y;
  f32 z = line->unknown00.z - sphere->unknown00.z;
  f32 projection = x * line->unknown30.x + y * line->unknown30.y + z * line->unknown30.z;
  f32 distance = (x * x + y * y + z * z) - sphere->unknown10 * sphere->unknown10;
  if (0.0f <= projection && 0.0f <= distance) {
    return false;
  }
  f32 discriminant = projection * projection - distance;
  if (discriminant <= 0.0f) {
    return false;
  }
  f32 hit = -projection - sqrtf(discriminant);
  if (hit < 0.0f || line->unknown64 < hit) {
    return false;
  }

  IDColiCallArg arg;
  arg.unknown00 = line->unknown30 * hit;
  arg.unknown00 += line->unknown00;
  arg.unknown10.x = arg.unknown00.x - sphere->unknown00.x;
  arg.unknown10.y = arg.unknown00.y - sphere->unknown00.y;
  arg.unknown10.z = arg.unknown00.z - sphere->unknown00.z;
  f32 length = sqrtf(arg.unknown10.x * arg.unknown10.x + arg.unknown10.y * arg.unknown10.y + arg.unknown10.z * arg.unknown10.z);
  if (length <= 0.000001f) {
    arg.unknown10 = mm::Vec3::zero;
  } else {
    arg.unknown10 *= 1.0f / length;
  }
  setStockParms(result, arg, hit, isBack);
  return true;
}

bool IDColiUtilColiResult::isLineSphere(IDColiResult &result, const IDColiInput &input, const void *data) { return isPartsLineSphere(result, &input.line, data, false); }

bool IDColiUtilColiResult::isLineBox(IDColiResult &result, const IDColiInput &input, const void *data) { return isPartsLineBox(result, &input.line, data, false, false); }

bool IDColiUtilColiResult::isLineInBox(IDColiResult &result, const IDColiInput &input, const void *data) { return isPartsLineBox(result, &input.line, data, false, true); }

bool IDColiUtilColiResult::isLineCapsule(IDColiResult &result, const IDColiInput &input, const void *data) { return isPartsLineCapsule(result, &input.line, data, false, false); }

bool IDColiUtilColiResult::isLineInCapsule(IDColiResult &result, const IDColiInput &input, const void *data) { return isPartsLineCapsule(result, &input.line, data, false, true); }

bool IDColiUtilColiResult::isLinePoli(IDColiResult &result, const IDColiInput &input, const void *data) { return false; }

bool IDColiUtilColiResult::isRaySphere(IDColiResult &result, const IDColiInput &input, const void *data) {
  if (isPartsLineSphere(result, &input.ray.m_cLLineWork[0], data, false)) {
    return true;
  }
  return isPartsLineSphere(result, &input.ray.m_cLLineWork[1], data, true);
}

bool IDColiUtilColiResult::isRayBox(IDColiResult &result, const IDColiInput &input, const void *data) {
  if (isPartsLineBox(result, &input.ray.m_cLLineWork[0], data, false, false)) {
    return true;
  }
  return isPartsLineBox(result, &input.ray.m_cLLineWork[1], data, true, false);
}

bool IDColiUtilColiResult::isRayInBox(IDColiResult &result, const IDColiInput &input, const void *data) {
  if (isPartsLineBox(result, &input.ray.m_cLLineWork[0], data, false, true)) {
    return true;
  }
  return isPartsLineBox(result, &input.ray.m_cLLineWork[1], data, true, true);
}

bool IDColiUtilColiResult::isRayCapsule(IDColiResult &result, const IDColiInput &input, const void *data) {
  if (isPartsLineCapsule(result, &input.ray.m_cLLineWork[0], data, false, false)) {
    return true;
  }
  return isPartsLineCapsule(result, &input.ray.m_cLLineWork[1], data, true, false);
}

bool IDColiUtilColiResult::isRayInCapsule(IDColiResult &result, const IDColiInput &input, const void *data) {
  if (isPartsLineCapsule(result, &input.ray.m_cLLineWork[0], data, false, true)) {
    return true;
  }
  return isPartsLineCapsule(result, &input.ray.m_cLLineWork[1], data, true, true);
}

bool IDColiUtilColiResult::isRayPoli(IDColiResult &result, const IDColiInput &input, const void *data) { return false; }

} // namespace idcoli

// Same order as in the game executable.
// clang-format off
#include "idcoli_util_coli_simple.cpp"
#include "idcoli_primitive.cpp"
// clang-format on
