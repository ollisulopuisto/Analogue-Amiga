# quartus_sta -t timing_report.tcl   (after a compile, in src/fpga)
# Writes output_files/timing_paths.rpt: which paths fail, and which paths cross
# between unrelated clocks and are therefore not timed.
project_open ap_core
create_timing_netlist
read_sdc
update_timing_netlist
set out output_files/timing_paths.rpt
report_clock_transfers -setup -file $out
report_sdc -ignored -append -file $out
foreach check {setup hold recovery removal} {
    report_timing -$check -npaths 3000 -less_than_slack 0 -pairs_only -detail summary -append -file $out
}
report_timing -setup -npaths 3 -less_than_slack 0 -detail full_path -append -file $out
report_timing -setup -false_path -npaths 1500 -pairs_only -detail summary -append -file $out
delete_timing_netlist
project_close
