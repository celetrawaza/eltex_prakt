PAYLOAD="client"

test_with_client() {
    local request="hello world!"
    local response="Reply to '${request}'"
    local expect="Received message payload: ${response}"
    local received="$("./${PAYLOAD}" "$request")"
    echo "Expected string: ${expect}"
    echo "Received string: ${received}"
    [[ "$expect" == "$received" ]]
}

set -e

test_with_client
