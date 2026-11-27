from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import Node


def generate_launch_description():
    topic_arg = DeclareLaunchArgument(
        'topic', default_value='chatter',
        description='Topic name for talker/listener'
    )
    talker_name_arg = DeclareLaunchArgument(
        'talker_node_name', default_value='talker',
        description='Node name for talker'
    )

    topic = LaunchConfiguration('topic')
    talker_name = LaunchConfiguration('talker_node_name')

    talker = Node(
        package='my_launch_demo_nodes',
        executable='talker',
        name=talker_name,
        output='screen',
    )

    listener = Node(
        package='my_launch_demo_nodes',
        executable='listener',
        output='screen',
        #remappings=[('chatter', topic)],
    )

    return LaunchDescription([
        topic_arg,
        talker_name_arg,
        talker,
        listener,
    ])