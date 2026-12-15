while read -r args; do
  echo ">>> ./codexion $args"
  timeout 10 ./codexion $args
  echo "[exit code: $?]"
  echo
done << 'EOF'
1 800 200 200 200 10 0 fifo
5 2000 200 200 200 10 0 fifo
5 2000 200 200 200 7 0 edf
5 500 200 200 200 10 0 fifo
5 2000 200 200 200 10 0 fifo
5 3000 200 200 200 10 400 fifo
5 3000 200 200 200 10 800 edf
4 800 200 200 200 3 10 fifo
5 800 200 100 100 5 10 edf
3 610 200 100 100 4 10 edf
1 400 100 100 100 3 10 fifo
4 150 200 100 100 3 10 fifo
2 300 100 50 50 5 250 fifo
4 800 200 100 100 0 10 fifo
EOF