/** UT-FI — Filtros (RF02). */
#include <math.h>
#include <unity.h>

#include "filter.h"

using namespace fd;
void setUp() {}
void tearDown() {}

void test_moving_average() {
    MovingAverage m(4);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 2.0f, m.push(2.0f));
    m.push(4.0f);
    m.push(6.0f);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 5.0f, m.push(8.0f));  // (2+4+6+8)/4
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 7.0f, m.push(10.0f)); // janela desliza: (4+6+8+10)/4
    TEST_ASSERT_EQUAL(4, m.count());
}

void test_moving_average_len_clamped() {
    MovingAverage m(1000);  // limitado a MAX
    for (int i = 0; i < 100; ++i) m.push(1.0f);
    TEST_ASSERT_EQUAL(MovingAverage::MAX, m.count());
}

void test_running_stats() {
    RunningStats s;
    const float v[] = {2, 4, 4, 4, 5, 5, 7, 9};
    for (float x : v) s.add(x);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 5.0f, s.mean());
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 2.0f, s.stddev());  // desvio populacional clássico
    s.reset();
    TEST_ASSERT_EQUAL_UINT32(0, s.count());
}

void test_svm() {
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 1.0f, computeSvm(0, 0, 1));
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, sqrtf(3.0f), computeSvm(1, 1, 1));
}

void test_angle_between() {
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 90.0f, angleBetweenDeg({1, 0, 0}, {0, 0, 1}));
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 180.0f, angleBetweenDeg({1, 0, 0}, {-2, 0, 0}));
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.0f, angleBetweenDeg({0, 0, 0}, {1, 0, 0}));
}

// Parado: a inclinação converge para a do acelerômetro
void test_complementary_static_tilt() {
    ComplementaryGravity f(0.98f);
    const float a = 30.0f * 3.14159265f / 180.0f;
    for (int i = 0; i < 500; ++i) f.update(cosf(a), 0, sinf(a), 0, 0, 0, 0.01f);
    TEST_ASSERT_FLOAT_WITHIN(0.5f, 30.0f, f.tiltFromXDeg());
}

// Rotação pura medida só pelo giroscópio (acelerômetro "mentindo" em queda livre ~0 g):
// o filtro deve acompanhar a rotação pela integração do giro.
void test_complementary_gyro_tracks_rotation() {
    ComplementaryGravity f(0.98f);
    f.reset({1, 0, 0});
    for (int i = 0; i < 50; ++i) f.update(0, 0, 0, 0, 180.0f, 0, 0.01f);  // 0,5 s a 180°/s = 90°
    const Vec3& g = f.gravity();
    const float ang = angleBetweenDeg(g, {1, 0, 0});
    TEST_ASSERT_FLOAT_WITHIN(5.0f, 90.0f, ang);
    TEST_ASSERT_TRUE(g.z > 0);  // sentido coerente com dg/dt = -w x g
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_moving_average);
    RUN_TEST(test_moving_average_len_clamped);
    RUN_TEST(test_running_stats);
    RUN_TEST(test_svm);
    RUN_TEST(test_angle_between);
    RUN_TEST(test_complementary_static_tilt);
    RUN_TEST(test_complementary_gyro_tracks_rotation);
    return UNITY_END();
}
