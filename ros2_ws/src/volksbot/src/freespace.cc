#include <chrono>
#include <memory>
#include <string>
#include <cmath>

#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/string.hpp"
#include "sensor_msgs/msg/laser_scan.hpp"
#include "geometry_msgs/msg/twist.hpp"
#include "volksface/msg/vel_gp.hpp"

using namespace std::chrono_literals;

/* This example creates a subclass of Node and uses a fancy C++11 lambda
* function to shorten the callback syntax, at the expense of making the
* code somewhat more difficult to understand at first glance. */

class freespace : public rclcpp::Node
{
public:
    freespace()
    : Node("freespace_navigation"), count_(0)
    {
        // create publisher
//        publisher_ = this->create_publisher<geometry_msgs::msg::Twist>("cmd_vel", 10);
        publisher_ = this->create_publisher<volksface::msg::VelGP>("Vel_gp", 10);
        auto callback =
        [this]() {
            timer_callback_gp();
        };
        // call timer callback every 500ms
        timer_ = this->create_wall_timer(50ms, callback);

        // create subscriber
        auto topic_callback =
        [this](sensor_msgs::msg::LaserScan::SharedPtr msg) {
                lidar_callback(msg);
//                RCLCPP_INFO(this->get_logger(), "I heard: '%ld'", msg->ranges.size());
            };
        subscription_ =
        this->create_subscription<sensor_msgs::msg::LaserScan>("scan", 10, topic_callback);

    }

private:
    // Create and publish twist msg
/*    void timer_callback_twist()
    {
        auto cmd = geometry_msgs::msg::Twist();

        if (!lidar_msg) return;

        double alpha = calc_freespace();
    
        // Forward velocity [m/s]
        cmd.linear.x = 0.5;

        // Rotation around z-axis [rad/s]
        cmd.angular.z = alpha;

        this->publisher_->publish(cmd);
    }
*/
    // Create and publish gp msg
    void timer_callback_gp()
    {
        if (!lidar_msg) return;

        auto cmd = volksface::msg::VelGP();
        double alpha = calc_freespace();
  //      RCLCPP_INFO(this->get_logger(), "Angle: '%f'", alpha);


  //      double half = 3.0/8.0 * M_PI *2;

 //       RCLCPP_INFO(this->get_logger(), "Half: '%f'", half);

        cmd.right = 10;
        cmd.left = 10;
        
        double delta = alpha * 4* 0.21;
        if(delta<0) {
            cmd.left -=delta*10;
            cmd.right += delta*10;
        } else {
            cmd.left -= delta*10;
            cmd.right += delta * 10;
        }
//        cmd.left *= delta+1;
//        cmd.right *= 1-delta;
        RCLCPP_INFO(this->get_logger(), "driving %f %f for angle %f and d%f", cmd.left, cmd.right, alpha, delta);


/*        if (alpha < half) {
            cmd.right = (half - alpha ) * 10;
            cmd.left = 0;
            RCLCPP_INFO(this->get_logger(), "Go left: '%f'", (half - alpha ) * 10);
        }
        else if(alpha > half) {
            cmd.left = (alpha - half) / half * 10;
            cmd.right = 0;
            RCLCPP_INFO(this->get_logger(), "Go right: '%f'", (alpha - half) / half * 10);

        } else 
        {
            cmd.right = 5;
            cmd.left = 5;
        }
*/
        this->publisher_->publish(cmd);
    }


    #define INVPIDIV180          57.29578               /*   180 / pi   */   
    #define EPSILON              0.000001               // vergleich von 2 doubles      
    #define max(a,b) ((a)<(b)?(b):(a))  

    double calc_freespace ()
    {
        long unsigned i;
        double phi;
        double sinsum = 0.0, cossum = 0.0;
        double orientation_weight = 0.0;
        double alpha = 0.0;

        //testen
        
        //  printf("*****************\n");
        for (i = 0; i < lidar_msg->ranges.size(); i++) {
            // -M_PI/2.0 fuer die verschiebung auf -90 bis 90 
            // macht in der summe +M_PI/2.0#

            phi = (double)i * lidar_msg->angle_increment+ lidar_msg->angle_min;
            // phi = atan2(y[i], x[i]) - M_PI/2.0;

            //printf("%d %f \n", i, phi);
            // cos(phi/2) gewichtet die werte nach vorne maximal und am 
            // rand entsprechend weniger (hier 0)
            // exp term fuer grosse distance ungefaehr 0 d.h. keine einfluss

            orientation_weight = cos(phi/1.2) * 1.0/(1.0+exp(-(lidar_msg->ranges[i]-3.0)/0.8));
            // kann aber nicht oben berechnet werden wegen scalierung von obigen wert
            // printf("%d %d %f %f\n",i,distance[i], INVPIDIV180 * phi, orientation_weight);
            sinsum += sin(phi)* orientation_weight;
            cossum += cos(phi)* orientation_weight;
        }
        //  printf("*****************\n");

        if (fabs(sinsum) > EPSILON) alpha = atan2(sinsum, cossum);
//        RCLCPP_INFO(this->get_logger(), "sinsum %f and cossum %f", sinsum, cossum);
        // printf("a %f \n",INVPIDIV180 * alpha);
        // hier noch checken ob was null wird 
        //  if (fabs(Back_sinsum) > EPSILON) alpha += atan2(Back_sinsum,Back_cossum);
        /*
        printf("alpha %f sinsum %f cossum %f \n",
                INVPIDIV180 * alpha,
                sinsum,
                cossum);
        */
        return alpha;
    }

    void lidar_callback(sensor_msgs::msg::LaserScan::SharedPtr msg)
    {
        lidar_msg = msg;
    }

    rclcpp::TimerBase::SharedPtr timer_;
    rclcpp::Publisher<volksface::msg::VelGP>::SharedPtr publisher_;
//    rclcpp::Publisher<geometry_msgs::msg::Twist>::SharedPtr publisher_;
    rclcpp::Subscription<sensor_msgs::msg::LaserScan>::SharedPtr subscription_;
    sensor_msgs::msg::LaserScan::SharedPtr lidar_msg;
    size_t count_;
};

int main(int argc, char * argv[])
{
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<freespace>());
    rclcpp::shutdown();
    return 0;
}