// Nombre que muestra Android para un archivo elegido ("Pokemon.gba"); las rutas content:// no lo traen.
#include <string>

#ifdef __ANDROID__
#include <SDL3/SDL_system.h>
#include <jni.h>

std::string nombreVisibleAndroid(const std::string& uri) {
  JNIEnv* env = static_cast<JNIEnv*>(SDL_GetAndroidJNIEnv());
  jobject actividad = static_cast<jobject>(SDL_GetAndroidActivity());
  if (!env || !actividad) return "";
  std::string nombre;
  env->PushLocalFrame(16);
  jclass claseUri = env->FindClass("android/net/Uri");
  jmethodID parse = env->GetStaticMethodID(claseUri, "parse", "(Ljava/lang/String;)Landroid/net/Uri;");
  jobject u = env->CallStaticObjectMethod(claseUri, parse, env->NewStringUTF(uri.c_str()));
  jmethodID resolvedor =
      env->GetMethodID(env->GetObjectClass(actividad), "getContentResolver", "()Landroid/content/ContentResolver;");
  jobject cr = env->CallObjectMethod(actividad, resolvedor);
  jmethodID query = env->GetMethodID(env->GetObjectClass(cr), "query",
                                     "(Landroid/net/Uri;[Ljava/lang/String;Ljava/lang/String;[Ljava/lang/"
                                     "String;Ljava/lang/String;)Landroid/database/Cursor;");
  jobjectArray columnas = env->NewObjectArray(1, env->FindClass("java/lang/String"), env->NewStringUTF("_display_name"));
  jobject cursor = env->CallObjectMethod(cr, query, u, columnas, nullptr, nullptr, nullptr);
  if (env->ExceptionCheck()) {
    env->ExceptionClear();
    cursor = nullptr;
  }
  if (cursor) {
    jclass claseCursor = env->GetObjectClass(cursor);
    if (env->CallBooleanMethod(cursor, env->GetMethodID(claseCursor, "moveToFirst", "()Z"))) {
      auto s = static_cast<jstring>(
          env->CallObjectMethod(cursor, env->GetMethodID(claseCursor, "getString", "(I)Ljava/lang/String;"), 0));
      if (s) {
        const char* c = env->GetStringUTFChars(s, nullptr);
        nombre = c ? c : "";
        env->ReleaseStringUTFChars(s, c);
      }
    }
    env->CallVoidMethod(cursor, env->GetMethodID(claseCursor, "close", "()V"));
  }
  if (env->ExceptionCheck()) env->ExceptionClear();
  env->PopLocalFrame(nullptr);
  env->DeleteLocalRef(actividad);
  return nombre;
}
#else
std::string nombreVisibleAndroid(const std::string&) { return ""; }
#endif
