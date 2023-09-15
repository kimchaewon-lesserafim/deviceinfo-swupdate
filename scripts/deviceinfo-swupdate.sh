#!/bin/sh
ulimit -c ${ULIMIT_CONFIGURATION:-0}
name="deviceinfo-swupdate"

case $1 in
    start|boot)
        $name -D
        ;;
    stop|shutdown)
        if [ -f /var/run/${name}.pid ]; then
            kill `cat /var/run/${name}.pid`
        else
            killall ${name}
        fi
        ;;
    debuginfo)
        ;;
    restart)
        $0 stop
        $0 start
        ;;
    log)
        echo "TODO log deviceinfo-swupdate plugin"
        ;;
    *)
        echo "Usage : $0 [start|boot|stop|debuginfo|log]"
        ;;
esac
