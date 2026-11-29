set breakpoint pending on
break -probe test_002_probe_before
break -probe test_002_probe_reentrant_before
break -probe test_002_probe_inline
break -probe test_002_probe_reentrant_after
break -probe test_002_probe_after
run

echo test_002_probe_before registers begin\n
info registers
echo test_002_probe_before registers end\n
echo test_002_probe_before stack begin\n
x /40gx $rsp
echo test_002_probe_before stack begin\n
continue

echo test_002_probe_reentrant_before registers end\n
info registers
echo test_002_probe_reentrant_before registers end\n
echo test_002_probe_reentrant_before stack begin\n
# offset is 16 because the nested function call goes to the version inside
# profiler library, which has stack frames.
x /40gx $rsp + 16
echo test_002_probe_reentrant_before stack begin\n
continue

echo test_002_probe_inline registers end\n
info registers
echo test_002_probe_inline registers end\n
echo test_002_probe_inline stack begin\n
# offset is 16 because the nested function call goes to the version inside
# profiler library, which has stack frames.
x /40gx $rsp + 8
echo test_002_probe_inline stack begin\n
continue

echo test_002_probe_reentrant_after registers end\n
info registers
echo test_002_probe_reentrant_after registers end\n
echo test_002_probe_reentrant_after stack begin\n
# offset is 16 because the nested function call goes to the version inside
# profiler library, which has stack frames.
x /40gx $rsp + 16
echo test_002_probe_reentrant_after stack begin\n
continue

echo test_002_probe_after registers end\n
info registers
echo test_002_probe_after registers end\n
echo test_002_probe_after stack begin\n
x /40gx $rsp
echo test_002_probe_after stack begin\n
continue
