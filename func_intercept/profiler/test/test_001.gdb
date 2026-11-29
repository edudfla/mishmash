set breakpoint pending on
break -probe test_001_probe_0
break -probe test_001_probe_1
break -probe test_001_probe_2
break -probe test_001_probe_3
run
echo test_001_probe_0 registers begin\n
info registers
echo test_001_probe_0 registers end\n
echo test_001_probe_0 stack begin\n
x /40gx $rsp
echo test_001_probe_0 stack begin\n
continue
echo test_001_probe_1 registers end\n
info registers
echo test_001_probe_1 registers end\n
echo test_001_probe_1 stack begin\n
# when intercepted function has frame pointer: -O0
# x /40gx $rsp + 16
# when intercepted function does not have frame pointer 
x /40gx $rsp + 8
echo test_001_probe_1 stack begin\n
continue
echo test_001_probe_2 registers end\n
info registers
echo test_001_probe_2 registers end\n
echo test_001_probe_2 stack begin\n
# when intercepted function has frame pointer: -O0
# x /40gx $rsp + 16
# when intercepted function does not have frame pointer 
x /40gx $rsp + 8
echo test_001_probe_2 stack begin\n
continue
echo test_001_probe_3 registers end\n
info registers
echo test_001_probe_3 registers end\n
echo test_001_probe_3 stack begin\n
x /40gx $rsp
echo test_001_probe_3 stack begin\n
continue
