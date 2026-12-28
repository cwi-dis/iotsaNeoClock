#include "iotsaBrightnessMod.h"
#include "iotsaConfigFile.h"

// How bright the clock is, the everyday knobs, are open; how it follows the
// light in the room is tuning, as a lamp's settings are ("lighttuning").
template<class Ctx> void IotsaBrightnessMod::_args(Ctx& ctx) {
  float newMax = maxBrightness;
  bool changed = ctx.arg("maxBrightness", newMax, IotsaContext::Saved);
#ifdef WITH_ADAPTATION
  float newMin = minBrightness;
  changed |= ctx.arg("minBrightness", newMin, IotsaContext::Saved);
  bool newAuto = autoBrightness;
  float newMinLevel = minLightLevel;
  float newMaxLevel = maxLightLevel;
  {
    IotsaContext::RightsScope rights(ctx);
    ctx.argsNeedRight("lighttuning");
    changed |= ctx.arg("autoBrightness", newAuto, IotsaContext::Saved);
    changed |= ctx.arg("minLightLevel", newMinLevel, IotsaContext::Saved);
    changed |= ctx.arg("maxLightLevel", newMaxLevel, IotsaContext::Saved);
  }
#endif
  if (!changed || ctx.failed()) return;
  if (!(newMax > 0 && newMax <= 1)) ctx.error(400, "maxBrightness: more than 0, at most 1");
#ifdef WITH_ADAPTATION
  if (!(newMin >= 0 && newMin <= newMax)) ctx.error(400, "minBrightness: 0 to maxBrightness");
  if (!(newMinLevel >= 0 && newMinLevel < newMaxLevel && newMaxLevel <= 1)) ctx.error(400, "minLightLevel, maxLightLevel: 0 to 1, minimum below maximum");
#endif
  if (ctx.failed()) return;
  maxBrightness = newMax;
#ifdef WITH_ADAPTATION
  minBrightness = newMin;
  autoBrightness = newAuto;
  minLightLevel = newMinLevel;
  maxLightLevel = newMaxLevel;
#endif
  updateBrightness();
}

void IotsaBrightnessMod::getHandler(IotsaApiContext& ctx) {
  ctx.show("maxBrightness", maxBrightness);
#ifdef WITH_ADAPTATION
  ctx.show("minBrightness", minBrightness);
  ctx.show("autoBrightness", autoBrightness);
  ctx.show("minLightLevel", minLightLevel);
  ctx.show("maxLightLevel", maxLightLevel);
  // Read-only
  ctx.show("lightLevel", lightLevel);
#endif
  ctx.show("brightness", curBrightness);
}

void IotsaBrightnessMod::putHandler(IotsaApiContext& ctx) {
  _args(ctx);
}

#ifdef IOTSA_WITH_WEB
void IotsaBrightnessMod::formHandler_args(IotsaWebContext& ctx) {
  _args(ctx);
}

void IotsaBrightnessMod::formHandler_fields(IotsaWebContext& ctx) {
  if (ctx.includesEveryday()) {
    IotsaWebContext::Form form(ctx, "Set");
#ifdef WITH_ADAPTATION
    ctx.showField("Maximum brightness", "maxBrightness", maxBrightness, IotsaWebContext::Saved, "0.0 to 1.0, in bright light, and always when not adapting");
    ctx.showField("Minimum brightness", "minBrightness", minBrightness, IotsaWebContext::Saved, "0.0 to 1.0, in the dark, only when adapting");
#else
    ctx.showField("Brightness", "maxBrightness", maxBrightness, IotsaWebContext::Saved, "0.0 to 1.0");
#endif
    ctx.showStatus("Brightness now", "brightness", String(curBrightness, 3));
  }
#ifdef WITH_ADAPTATION
  if (ctx.includesSettings()) {
    IotsaContext::RightsScope rights(ctx);
    ctx.argsNeedRight("lighttuning");
    IotsaWebContext::Form form(ctx, "Save", "Adapting to the light in the room");
    ctx.showCheckbox("Adapt to ambient light", "autoBrightness", autoBrightness, IotsaWebContext::Saved);
    ctx.showStatus("Light level now", "lightLevel", String(lightLevel, 3));
    ctx.showField("Minimum light level", "minLightLevel", minLightLevel, IotsaWebContext::Saved, "0.0 to 1.0, gives the minimum brightness");
    ctx.showField("Maximum light level", "maxLightLevel", maxLightLevel, IotsaWebContext::Saved, "0.0 to 1.0, gives the maximum brightness");
  }
#endif
}
#endif // IOTSA_WITH_WEB

void IotsaBrightnessMod::setup() {
  pinMode(A0, INPUT);
  configLoad();
}

void IotsaBrightnessMod::lateSetup() {
  name = "brightness";
  api.setup("brightness", true, true);
}

void IotsaBrightnessMod::configLoad() {
  IotsaConfigFileLoad cf("/config/brightness.cfg");
  // Until 2.9.2 these were called brightnessFactor and minBrightnessFactor.
  if (!cf.get("maxBrightness", maxBrightness, 1.0)) cf.get("brightnessFactor", maxBrightness, 1.0);
#ifdef WITH_ADAPTATION
  int ab;
  cf.get("autoBrightness", ab, 0);
  autoBrightness = (bool)ab;
  if (!cf.get("minBrightness", minBrightness, 0.0)) cf.get("minBrightnessFactor", minBrightness, 0.0);
  cf.get("minLightLevel", minLightLevel, 0.0);
  cf.get("maxLightLevel", maxLightLevel, 1.0);
#endif
  updateBrightness();
}

void IotsaBrightnessMod::configSave() {
  IotsaConfigFileSave cf("/config/brightness.cfg");
  cf.put("maxBrightness", maxBrightness);
#ifdef WITH_ADAPTATION
  cf.put("autoBrightness", int(autoBrightness));
  cf.put("minBrightness", minBrightness);
  cf.put("minLightLevel", minLightLevel);
  cf.put("maxLightLevel", maxLightLevel);
#endif
}

void IotsaBrightnessMod::updateBrightness() {
  curBrightness = maxBrightness;
#ifdef WITH_ADAPTATION
  if (autoBrightness) {
    float fraction = 1;
    if (lightLevel <= minLightLevel) {
      fraction = 0;
    } else if (lightLevel < maxLightLevel) {
      fraction = (lightLevel - minLightLevel) / (maxLightLevel - minLightLevel);
    }
    curBrightness = minBrightness + fraction * (maxBrightness - minBrightness);
  }
#endif
}

void IotsaBrightnessMod::loop() {
#ifdef WITH_ADAPTATION
  static uint32_t notBefore;
  if (millis() < notBefore) return;
  notBefore = millis() + 100;
  int light = analogRead(A0);
#ifdef ESP32
  float newLightLevel = light/4095.0; // 12 bits
#else
  float newLightLevel = light/1024.0; // 10 bits
#endif
  lightLevel = ((DECAY-1)*lightLevel+newLightLevel)/DECAY;
  updateBrightness();
#endif
}

String IotsaBrightnessMod::info() {
  String rv = "<p>Brightness currently ";
  rv += String(int(curBrightness*100));
  rv += "%";
#ifdef WITH_ADAPTATION
  if (autoBrightness) {
    rv += " (adapting to ambient light, min ";
    rv += String(int(minBrightness*100));
    rv += "% max ";
    rv += String(int(maxBrightness*100));
    rv += "%)";
  }
#endif
#ifdef WITH_ADAPTATION
  rv += ", ambient light level ";
  rv += String(int(lightLevel*100));
  rv += "%";
#endif
  rv += ". See <a href='/brightness'>/brightness</a> to change, or <a href='/api/brightness'>/api/brightness</a> for the REST API.</p>";
  return rv;
}

float IotsaBrightnessMod::brightness() {
  return curBrightness;
}
