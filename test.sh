#!/bin/bash
set -u

ROOT_DIR=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
DEFAULT_CONFIG="$ROOT_DIR/config_files/standard.config"

open_terminal()
{
	local title=$1
	local command=$2

	if command -v gnome-terminal >/dev/null 2>&1; then
		gnome-terminal --title="$title" -- bash -c "$command"
	elif command -v x-terminal-emulator >/dev/null 2>&1; then
		x-terminal-emulator -T "$title" -e bash -c "$command"
	elif command -v xterm >/dev/null 2>&1; then
		xterm -T "$title" -e bash -c "$command"
	else
		echo "No graphical terminal was found." >&2
		exit 1
	fi
}

resolve_config()
{
	local config=$1

	if [[ $config != /* ]]; then
		config="$ROOT_DIR/$config"
	fi
	if [[ ! -f $config ]]; then
		echo "Configuration file not found: $config" >&2
		exit 1
	fi
	printf '%s\n' "$config"
}

read_enabled_ports()
{
	awk '
	{
		sub(/#.*/, "")
		if ($1 != "listen" || NF < 2)
			next
		port = $2
		sub(/;$/, "", port)
		sub(/^.*:/, "", port)
		if (port ~ /^[0-9]+$/ && !seen[port]++)
			print port
	}' "$1"
}

run_server()
{
	local config=$1

	cd "$ROOT_DIR"
	echo "Starting WebServer with $config"
	echo "WebServer is running. Press ENTER to close this terminal."
	./WebServer "$config"
	read -r
}

send_request()
{
	local name=$1
	shift

	echo
	echo "===== $name ====="
	curl --http1.1 --silent --show-error --max-time 2 "$@" \
		|| test "$?" -eq 28
	echo
}

run_tests()
{
	local test_name=$1
	local port=$2
	local body_file="/tmp/webserv-${test_name// /-}.txt"
	local choice

	cd "$ROOT_DIR"
	echo "Sending requests to 127.0.0.1:$port"
	while true; do
		echo
		echo "===== $test_name ====="
		echo "1) GET with headers"
		echo "2) POST with a short body"
		echo "3) POST with a large body"
		echo "4) POST in chunks"
		echo "5) DELETE with headers"
		echo "6) Slow POST upload"
		echo "0) Exit"
		read -r -p "Select a test: " choice

		case $choice in
			1)
				send_request "GET with headers" \
					-X GET "http://127.0.0.1:$port/headers" \
					-H "X-Test-Terminal: $test_name" \
					-H "Accept: application/json"
				;;
			2)
				send_request "POST with a short body" \
					-X POST "http://127.0.0.1:$port/body-short" \
					-H "X-Test-Terminal: $test_name" \
					-H "Content-Type: text/plain" \
					--data "short body"
				;;
			3)
				send_request "POST with a large body" \
					-X POST "http://127.0.0.1:$port/body-large" \
					-H "X-Test-Terminal: $test_name" \
					-H "Content-Type: text/plain" \
					--data-binary <(head -c 2048 /dev/zero | tr '\0' A)
				;;
			4)
				send_request "POST in chunks" \
					-X POST "http://127.0.0.1:$port/body-chunked" \
					-H "X-Test-Terminal: $test_name" \
					-H "Transfer-Encoding: chunked" \
					--data-binary <(printf 'part-1\n'; sleep 1;
						printf 'part-2\n'; sleep 1; printf 'part-3\n')
				;;
			5)
				send_request "DELETE with headers" \
					-X DELETE "http://127.0.0.1:$port/resource/42" \
					-H "X-Test-Terminal: $test_name" \
					-H "Authorization: Bearer test-token"
				;;
			6)
				printf 'ABCDEFGHIJKLMNOPQRSTUVWXYZ%.0s' {1..10} > "$body_file"
				send_request "Slow POST upload" \
					-v --limit-rate 10B --max-time 40 \
					-X POST "http://127.0.0.1:$port/" \
					-H "X-Test-Terminal: $test_name" \
					--data-binary "@$body_file"
				;;
			0)
				break
				;;
			*)
				echo "Invalid option."
				;;
		esac
	done

	rm -f "$body_file"
	echo "$test_name finished."
	read -r -p "Press ENTER to close..."
}

case ${1:-} in
	--server)
		run_server "$(resolve_config "${2:-$DEFAULT_CONFIG}")"
		;;
	--tests)
		if [[ ! ${3:-} =~ ^[0-9]+$ ]]; then
			echo "Usage: $0 --tests <name> <port>" >&2
			exit 1
		fi
		run_tests "${2:-Tests}" "$3"
		;;
	*)
		config=$(resolve_config "${1:-$DEFAULT_CONFIG}")
		mapfile -t ports < <(read_enabled_ports "$config")
		if (( ${#ports[@]} == 0 )); then
			echo "No listen port found in $config." >&2
			exit 1
		fi
		echo "Enabled ports: ${ports[*]}"
		tests_b_port=${ports[0]}
		if (( ${#ports[@]} > 1 )); then
			tests_b_port=${ports[1]}
		else
			echo "Only one port is configured; both test windows will use port ${ports[0]}."
		fi

		make re
		printf -v server_command '%q --server %q' "$ROOT_DIR/test.sh" "$config"
		printf -v tests_a_command '%q --tests %q %q' "$ROOT_DIR/test.sh" "Test A" "${ports[0]}"
		printf -v tests_b_command '%q --tests %q %q' "$ROOT_DIR/test.sh" "Test B" "$tests_b_port"
		open_terminal "WebServer" "$server_command"
		sleep 1
		open_terminal "Tests A - ${ports[0]}" "$tests_a_command"
		open_terminal "Tests B - $tests_b_port" "$tests_b_command"
		;;
esac
