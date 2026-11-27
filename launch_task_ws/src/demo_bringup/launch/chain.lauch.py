from launch import LaunchDescription
from launch.actions import (
    RegisterEventHandler, LogInfo, EmitEvent, TimerAction
)
from launch.event_handlers import OnProcessExit
from launch.events import Shutdown
from launch_ros.actions import Node


def generate_launch_description():
    talker = Node(
        package='demo_nodes_cpp', executable='talker',
        name='talker', output='screen',
    )

    listener = Node(
        package='demo_nodes_cpp', executable='listener',
        name='listener', output='screen',
    )

    monitor = Node(
        package='demo_monitor', executable='monitor',
        name='monitor', output='screen',
    )

    # ① talker 退出 → 打印日志，并启动 monitor
    on_talker_exit = RegisterEventHandler(
        OnProcessExit(
            target_action=talker,
            on_exit=[
                LogInfo(msg='[chain] talker 已退出（发满 10 条）。'),
                LogInfo(msg='[chain] 现在启动 monitor ...'),
                monitor,
            ],
        )
    )

    # ② monitor 启动后延时 5 秒，主动关闭它
    # 用一个 TimerAction 在 monitor 启动 5 秒后发出 Shutdown
    # 这样 monitor 收到 SIGINT，走它自己的优雅关闭路径，打印关闭日志
    shutdown_after_monitor = TimerAction(
        period=5.0,
        actions=[
            LogInfo(msg='[chain] monitor 运行 5 秒结束，发出 Shutdown 事件。'),
            EmitEvent(event=Shutdown(reason='chain task complete')),
        ],
    )

    # 把 shutdown_after_monitor 绑定到 monitor 的启动事件上
    # 用 OnProcessStart 监听 monitor 启动，启动后注册 TimerAction
    from launch.event_handlers import OnProcessStart
    on_monitor_start = RegisterEventHandler(
        OnProcessStart(
            target_action=monitor,
            on_start=[shutdown_after_monitor],
        )
    )

    return LaunchDescription([
        talker,
        listener,
        on_talker_exit,
        on_monitor_start,
    ])