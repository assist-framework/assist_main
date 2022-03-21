import os
from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch_ros.actions import Node


def generate_launch_description():
    ld = LaunchDescription()
    ld.add_action(Node(
        package='ros2_main',
        name='toto',
        executable='ros2_main',
        namespace='ros2_main',
        output='screen',
        parameters=[
                    {'scene': "../../ros2_gui/launch/geomagic.flow"},
                   ]
    ))
    return ld
