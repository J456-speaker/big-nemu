#include "emu/Emulador.h"

#include <mgba/flags.h>
#include <mgba/core/blip_buf.h>
#include <mgba/core/config.h>
#include <mgba/core/core.h>
#include <mgba/core/serialize.h>
#include <mgba-util/vfs.h>

#include <fcntl.h>

#include <algorithm>
#include <cstdlib>

namespace fs = std::filesystem;

namespace {
// Al guardar un estado se incluye la partida del cartucho para poder restaurarla
// si hiciera falta, pero al cargar solo se restaura el reloj: así cargar un estado
// nunca pisa la partida guardada del juego (.sav).
constexpr int kFlagsGuardar = SAVESTATE_SAVEDATA | SAVESTATE_RTC | SAVESTATE_METADATA;
constexpr int kFlagsCargar = SAVESTATE_RTC;
constexpr int kMaxAncho = 256;
constexpr int kMaxAlto = 224;
}  // namespace

std::unique_ptr<Emulador> Emulador::abrir(const RomCargada& rom, const fs::path& rutaSav,
                                          int frecuenciaAudio, std::string& error) {
  const char* kError = "mGBA no pudo abrir este juego.";
  std::unique_ptr<Emulador> e(new Emulador());
  e->rom_ = rom.datos;

  VFile* vf = VFileFromMemory(e->rom_.data(), e->rom_.size());
  if (!vf) { error = kError; return nullptr; }
  e->core_ = mCoreFindVF(vf);
  if (!e->core_ || !e->core_->init(e->core_)) {
    vf->close(vf);
    if (e->core_) free(e->core_);  // núcleo reservado por mCoreFindVF sin inicializar
    e->core_ = nullptr;
    error = kError;
    return nullptr;
  }
  mCore* c = e->core_;
  mCoreInitConfig(c, nullptr);
  mCoreConfigSetDefaultIntValue(&c->config, "useBios", 0);
  mCoreConfigSetDefaultIntValue(&c->config, "sgb.borders", 0);
  // mGBA arranca con el volumen interno en 0; sus propios programas lo ponen al 100 % (0x100).
  mCoreConfigSetDefaultIntValue(&c->config, "volume", 0x100);
  mCoreLoadForeignConfig(c, &c->config);

  e->imagen_.assign(kMaxAncho * kMaxAlto, 0);
  c->setVideoBuffer(c, reinterpret_cast<color_t*>(e->imagen_.data()), kMaxAncho);
  c->setAudioBufferSize(c, 2048);

  if (!c->loadROM(c, vf)) {
    vf->close(vf);
    error = kError;
    return nullptr;  // el destructor libera el núcleo
  }
  if (!mCoreLoadSaveFile(c, rutaSav.u8string().c_str(), false)) {
    error = "No se pudo crear el archivo de partida en la carpeta Datos.";
    return nullptr;
  }
  c->reset(c);

  unsigned w = 0, h = 0;
  c->desiredVideoDimensions(c, &w, &h);
  e->ancho_ = (int)w;
  e->alto_ = (int)h;
  // El búfer se reconfigura con el ancho real para que imagen() sea contigua.
  c->setVideoBuffer(c, reinterpret_cast<color_t*>(e->imagen_.data()), w);

  e->izq_ = c->getAudioChannel(c, 0);
  e->der_ = c->getAudioChannel(c, 1);
  blip_set_rates(e->izq_, c->frequency(c), frecuenciaAudio);
  blip_set_rates(e->der_, c->frequency(c), frecuenciaAudio);
  return e;
}

Emulador::~Emulador() {
  if (!core_) return;
  guardarPartida();
  core_->unloadROM(core_);
  mCoreConfigDeinit(&core_->config);
  core_->deinit(core_);
}

void Emulador::ejecutarCuadro(uint16_t botones) {
  core_->setKeys(core_, botones);
  core_->runFrame(core_);
}

size_t Emulador::leerAudio(int16_t* destino, size_t maxCuadros) {
  size_t n = std::min<size_t>(maxCuadros, (size_t)blip_samples_avail(izq_));
  n = std::min<size_t>(n, (size_t)blip_samples_avail(der_));
  if (n == 0) return 0;
  blip_read_samples(izq_, destino, (int)n, 1);
  blip_read_samples(der_, destino + 1, (int)n, 1);
  return n;
}

bool Emulador::guardarEstado(const fs::path& ruta) {
  VFile* vf = VFileOpen(ruta.u8string().c_str(), O_CREAT | O_TRUNC | O_RDWR);
  if (!vf) return false;
  bool ok = mCoreSaveStateNamed(core_, vf, kFlagsGuardar);
  vf->close(vf);
  return ok;
}

bool Emulador::cargarEstado(const fs::path& ruta) {
  VFile* vf = VFileOpen(ruta.u8string().c_str(), O_RDONLY);
  if (!vf) return false;
  bool ok = mCoreLoadStateNamed(core_, vf, kFlagsCargar);
  vf->close(vf);
  return ok;
}

void Emulador::reiniciar() { core_->reset(core_); }

void Emulador::guardarPartida() {
  // mGBA escribe la partida en el archivo .sav por su cuenta mientras el juego
  // corre y al descargar el ROM (destructor). No hace falta copiarla aquí.
}

double Emulador::cuadrosPorSegundo() const {
  return (double)core_->frequency(core_) / (double)core_->frameCycles(core_);
}
