#include <iostream>
#include <memory>
#include <thread>

#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/point_cloud2.hpp>
#include <pcl_conversions/pcl_conversions.h>

#include <pcl/io/pcd_io.h>
#include <pcl/io/ply_io.h>
#include <pcl/point_types.h>
#include <pcl/point_cloud.h>

#include <portable-file-dialogs.h>

#include <glk/pointcloud_buffer.hpp>
#include <glk/pointcloud_buffer_pcl.hpp>
#include <glk/primitives/primitives.hpp>

#include <guik/viewer/light_viewer.hpp>

class PointCloudViewer : public rclcpp::Node {
public:
  PointCloudViewer() : Node("pointcloud_viewer") {
    viewer_ = guik::LightViewer::instance();

    subscription_ = this->create_subscription<sensor_msgs::msg::PointCloud2>(
      "/points",
      10,
      std::bind(&PointCloudViewer::pointcloud_callback,
                this,
                std::placeholders::_1));

    RCLCPP_INFO(this->get_logger(),
                "PointCloud viewer started. Waiting for /points topic...");
  }

  ~PointCloudViewer() {
    viewer_->remove_drawable("live_pointcloud");
  }

private:
  void pointcloud_callback(const sensor_msgs::msg::PointCloud2::SharedPtr msg) {
    pcl::PointCloud<pcl::PointXYZ>::Ptr cloud(
      new pcl::PointCloud<pcl::PointXYZ>);
    pcl::fromROSMsg(*msg, *cloud);

    if (cloud->empty()) {
      RCLCPP_WARN(this->get_logger(), "Received empty point cloud");
      return;
    }

    auto cloud_buffer = glk::create_point_cloud_buffer(*cloud);
    viewer_->update_drawable("live_pointcloud", cloud_buffer, guik::Rainbow());

    RCLCPP_INFO_THROTTLE(this->get_logger(),
                         *this->get_clock(),
                         1000,
                         "Received point cloud with %zu points",
                         cloud->size());
  }

  rclcpp::Subscription<sensor_msgs::msg::PointCloud2>::SharedPtr subscription_;
  guik::LightViewer*                                             viewer_;
};

int main(int argc, char** argv) {
  rclcpp::init(argc, argv);

  auto node   = std::make_shared<PointCloudViewer>();
  auto viewer = guik::LightViewer::instance();

  std::vector<std::string> filenames;

  viewer->register_ui_callback("controls", [&]() {
    ImGui::Text("PointCloud2 Subscriber Status:");
    ImGui::Text("Topic: /points");

    if (ImGui::Button("Clear Display")) {
      viewer->remove_drawable("live_pointcloud");
    }

    if (ImGui::Button("load PLY file")) {
      std::vector<std::string> results =
        pfd::open_file("choose PLY file",
                       "/home/rtc/Documents/code/ICP/small_gicp/data/")
          .result();
      if (!results.empty()) {
        filenames.push_back(results[0]);

        pcl::PointCloud<pcl::PointXYZ>::Ptr cloud(
          new pcl::PointCloud<pcl::PointXYZ>);
        pcl::io::loadPLYFile(results[0], *cloud);

        auto cloud_buffer = glk::create_point_cloud_buffer(*cloud);
        viewer->update_drawable(results[0],
                                cloud_buffer,
                                guik::FlatColor(
                                  Eigen::Vector4f(0.8f, 0.8f, 0.8f, 1.0f)));
      }
    }

    for (int i = 0; i < filenames.size(); i++) {
      std::string button_name = "remove##" + std::to_string(i);
      std::string filename    = filenames[i];
      if (ImGui::Button(button_name.c_str())) {
        viewer->remove_drawable(filenames[i]);
        filenames.erase(filenames.begin() + i);
      }

      ImGui::SameLine();
      ImGui::Text("%s", filename.c_str());
    }
  });

  // Run ROS2 spinning in separate thread
  std::thread ros_thread([node]() { rclcpp::spin(node); });

  viewer->spin();

  rclcpp::shutdown();
  ros_thread.join();

  return 0;
}