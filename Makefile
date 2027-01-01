.PHONY: host-test generate

generate:
	python3 tools/generate_contract.py

host-test: generate
	$(CXX) -std=c++11 -Wall -Wextra -Werror -pedantic \
		-Iinclude tests/test_connect.cpp src/Connect.cpp -o .host-connect-tests
	./.host-connect-tests
	rm -f .host-connect-tests

clean:
	rm -f .host-connect-tests
