#include <gtest/gtest.h>
#include <QCoreApplication>
#include <QSqlDatabase>
#include <opencv2/imgproc.hpp>

TEST(Runtime, SQLite) {
    auto db = QSqlDatabase::addDatabase("QSQLITE");
    db.setDatabaseName(":memory:");
    ASSERT_TRUE(db.open());
}

TEST(Runtime, BgrConversion) {
    cv::Mat red(1, 1, CV_8UC3, cv::Scalar(0, 0, 255)), gray;
    cv::cvtColor(red, gray, cv::COLOR_BGR2GRAY);
    EXPECT_EQ(gray.at<uchar>(0, 0), 76);
}

int main(int argc, char** argv) {
    QCoreApplication app(argc, argv);
    qInfo() << "Qt" << qVersion() << "OpenCV" << CV_VERSION << QSysInfo::prettyProductName();
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}