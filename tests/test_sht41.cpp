#include <gtest/gtest.h>

#include "sht41_math.h"

/* 既知の入力に対する固定ベクトルを使い、CRC多項式と初期値の実装が正しいことを確認する。 */
TEST(Sht41Crc8, CalculatesExpectedVectors) {
    const uint8_t be[] = {0xBE, 0xEF};
    const uint8_t zero[] = {0x00, 0x00};
    const uint8_t ff[] = {0xFF, 0xFF};

    EXPECT_EQ(sht41_crc8(be, sizeof(be)), 0x92);
    EXPECT_EQ(sht41_crc8(zero, sizeof(zero)), 0x81);
    EXPECT_EQ(sht41_crc8(ff, sizeof(ff)), 0xAC);
}

/* 正しいCRCは受理し、1ビットでも異なるCRCは表示へ使う前に拒否されることを確認する。 */
TEST(Sht41Crc8, VerifiesOrRejectsData) {
    const uint8_t data[] = {0xBE, 0xEF};

    EXPECT_TRUE(sht41_verify_crc(data, sizeof(data), 0x92));
    EXPECT_FALSE(sht41_verify_crc(data, sizeof(data), 0x93));
}

/* 生値の端点を使い、温度式と湿度式の変換範囲が仕様の境界値になることを確認する。 */
TEST(Sht41Conversion, ConvertsKnownBoundaryValues) {
    EXPECT_NEAR(sht41_raw_to_temperature(0), -45.0, 0.000001);
    EXPECT_NEAR(sht41_raw_to_temperature(65535), 130.0, 0.000001);
    EXPECT_EQ(sht41_raw_to_humidity(0), 0);
    EXPECT_EQ(sht41_raw_to_humidity(65535), 100);
}

/* 中間値の丸め方向と上限値のクランプが、表示する整数湿度として妥当かを確認する。 */
TEST(Sht41Conversion, RoundsHumidityAndClampsRange) {
    EXPECT_EQ(sht41_raw_to_humidity(32767), 56);
    EXPECT_EQ(sht41_raw_to_humidity(65535), 100);
}
