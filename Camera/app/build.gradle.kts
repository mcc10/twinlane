plugins { id("com.android.application"); id("org.jetbrains.kotlin.android") }
android {
    namespace = "com.twinlane.camera"
    compileSdk = 35
    defaultConfig { applicationId = "com.twinlane.camera"; minSdk = 26; targetSdk = 35; versionCode = 2; versionName = "0.2.0" }
    // Signed with the build computer's test key. No key is kept in this public repo.
    buildTypes { release { isMinifyEnabled = false; signingConfig = signingConfigs.getByName("debug") } }
    compileOptions { sourceCompatibility = JavaVersion.VERSION_17; targetCompatibility = JavaVersion.VERSION_17 }
    kotlinOptions { jvmTarget = "17" }
}
dependencies {
    val camerax = "1.4.2"
    implementation("androidx.camera:camera-camera2:$camerax")
    implementation("androidx.camera:camera-lifecycle:$camerax")
    implementation("androidx.camera:camera-view:$camerax")
    implementation("androidx.activity:activity-ktx:1.9.3")
}
