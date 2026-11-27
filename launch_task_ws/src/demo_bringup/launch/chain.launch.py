from launch import LaunchDescription
from launch.actions import (
    RegisterEventHandler, LogInfo, EmitEvent, TimerAction
)
from launch.event_handlers import OnProcessExit
from launch.events import Shutdown
from launch_ros.actions import Node


def generate_launch_description():
    talker = Node(
        package='my_launch_demo_nodes', executable='talker',
        name='talker', output='screen', emulate_tty=True,
    )
    listener = Node(
        package='my_launch_demo_nodes', executable='listener',
        name='listener', output='screen', emulate_tty=True,
    )
    monitor = Node(
        package='demo_monitor', executable='monitor',
        name='monitor', output='screen', emulate_tty=True,
    )

    # talker 退出 → 打印日志，延时 3 秒后发出 Shutdown
    on_talker_exit = RegisterEventHandler(
        OnProcessExit(
            target_action=talker,
            on_exit=[
                LogInfo(msg='[chain] talker 已退出（10 条消息发完）。'),
                LogInfo(msg='[chain] 3 秒后发出 Shutdown，listener 和 monitor 将优雅关闭。'),
                TimerAction(
                    period=3.0,
                    actions=[
                        LogInfo(msg='[chain] 发出 Shutdown 事件'),
                        EmitEvent(event=Shutdown(reason='talker finished')),
                    ],
                ),
            ],
        )
    )

    return LaunchDescription([
        talker,
        listener,
        monitor,
        on_talker_exit,
    ])