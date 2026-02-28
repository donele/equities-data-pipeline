#!/bin/bash
# pmodel.sh
# Signal calculation, fitting, analysis for the production model.

# Funciton definitions.
function usage {
echo "Usage"
echo "  ${0##*/} US 20130215"
echo "  ${0##*/} US 20130215 auto"
echo "  ${0##*/} US index"
echo "  ${0##*/} US index 20130215"
echo "  ${0##*/} US index 20130215 20130603"
echo "  ${0##*/} US sample"
echo "  ${0##*/} US sample 20130215"
echo "  ${0##*/} US sample 20130215 20130603"
echo "  ${0##*/} US sample om|tm|ome"
echo "  ${0##*/} US sample om|tm|ome 20130215"
echo "  ${0##*/} US sample om|tm|ome 20130215 20130603"
echo "  ${0##*/} US fit 20130215"
echo "  ${0##*/} US fit om|tm|ome 20130215"
echo "  ${0##*/} US ana 20130215 20130215 20130603"
echo "  ${0##*/} US ana om|tm|ome 20130215 20130215 20130603"
echo "  ${0##*/} US ana om|tm|ome 20130215 20130603"
echo "  ${0##*/} US write 20130215"
echo "  ${0##*/} US write om|tm|ome 20130215"
}

function valid_market {
[[ "$1" == "US" || "$1" == "UF" || "$1" == "CA" || "$1" == "EU" || "$1" == "AT" || "$1" == "AH" || "$1" == "KR" || "$1" == "AS" || "$1" == "MJ" || "$1" == "SS" ]]
}

function do_event {
[[ "$1" == "US" || "$1" == "UF" || "$1" == "CA" || "$1" == "EU" ]]
}

function valid_action {
[[ "$1" == "index" || "$1" == "sample" || "$1" == "fit" || "$1" == "ana" || "$1" == "write" ]]
}

function valid_type {
[[ "$1" == "om" || "$1" == "tm" || "$1" == "ome" ]]
}

function valid_date {
(( $1 > 20000000 && $1 < 30000000 ))
}

function valid_range {
(( $1 > 20000000 && $1 < 30000000 && $2 > 20000000 && $2 < 30000000 && $1 <= $2 ))
}

function call_index {
if (( $# == 1 )); then
	# <market>
	mx index_auto.conf -a "set model $1" $print > $log_dir/index_$1_auto_$yyyymmdd.log 2>&1
elif (( $# == 2 )) && valid_date $2; then
	# <market> <udate>
	mx index_all.conf -a "set model $1" -a "set udate $2" $print > $log_dir/index_$1_u$2.log 2>&1
elif (( $# == 3 )) && valid_range $2 $3; then
	# <market> <ndatesFront> <dateFrom> <dateTo>
	mx index_range.conf -a "set model $1" -a "set dateFrom $2" -a "set dateTo $3" $print > $log_dir/index_$1_$2_$3.log 2>&1
fi
}

function call_sample {
if ! do_event $1 && [[ "$2" == "ome" ]]; then
	return
fi

if (( $# == 2 )); then
	# <market> <om|tm|ome>
	mx sample_$2_auto.conf -a "set model $1" $print > $log_dir/sample_$1_$2_auto_$yyyymmdd.log 2>&1
elif (( $# == 3 )) && valid_date $3; then
	# <market> <om|tm|ome> <udate>
	mx sample_$2_all.conf -a "set model $1" -a "set udate $3" $print > $log_dir/sample_$1_$2_all_u$3.log 2>&1
elif (( $# == 4 )) && valid_range $3 $4; then
	# <market> <om|tm|ome> <dateFrom> <dateTo>
	mx sample_$2_range.conf -a "set model $1" -a "set dateFrom $3" -a "set dateTo $4" $print > $log_dir/sample_$1_$2_$3_$4.log 2>&1
fi
}

function call_sample_all {
if (( $# == 1 )); then
	(call_sample $1 tm &); (call_sample $1 om && call_sample $1 ome) &
elif (( $# == 2 )); then
	(call_sample $1 tm $2 &); (call_sample $1 om $2 && call_sample $1 ome $2) &
elif (( $# == 3 )); then
	(call_sample $1 tm $2 $3 &); (call_sample $1 om $2 $3 && call_sample $1 ome $2 $3) &
fi
}

function call_fit {
if ! do_event $1 && [[ "$2" == "ome" ]]; then
	return
fi

if (( $# == 3 )) && valid_type $2 && valid_date $3; then
	# <market> <om|tm|ome> <udate>
	mx fit_$2.conf -a "set model $1" -a "set udate $3" $print > $log_dir/fit_$1_$2_u$3.log 2>&1
fi
}

function call_fit_all {
if (( $# == 2 )) && valid_date $2; then
	(call_fit $1 om $2 &); (call_fit $1 ome $2 &); call_fit $1 tm $2 &
fi
}

function call_ana {
if ! do_event $1 && [[ "$2" == "ome" ]]; then
	return
fi

if (( $# == 5 )) && valid_date $3 && valid_range $4 $5; then
	# <market> <om|tm|ome> <udate> <dateFrom> <dateTo>
	mx ana_$2.conf -a "set model $1" -a "set udate $3" -a "set dateFrom $4" -a "set dateTo $5" $print > $log_dir/ana_$1_$2_u$3_$4_$5.log 2>&1
elif (( $# == 4 )) && valid_range $3 $4; then
	# <market> <om|tm|ome> <dateFrom> <dateTo>
	mx ana_$2_roll.conf -a "set model $1" -a "set udate 0" -a "set dateFrom $3" -a "set dateTo $4" $print > $log_dir/ana_$1_$2_$3_$4.log 2>&1
fi
}

function call_ana_all {
if (( $# == 4 )); then
	(call_ana $1 om $2 $3 $4 &); (call_ana $1 ome $2 $3 $4 &); call_ana $1 tm $2 $3 $4 &
fi
}

function call_write {
if ! do_event $1 && [[ "$2" == "ome" ]]; then
	return
fi

if (( $# == 3 )) && valid_date $3; then
	mx write_$2.conf -a "set model $1" -a "set udate $3" $print > $log_dir/write_$1_$2_$3.log 2>&1
fi
}

function call_write_all {
if (( $# == 2 )); then
	(call_write $1 om $2 &); (call_write $1 ome $2 &); call_write $1 tm $2 &
fi
}
# END Function definitions.


# Set the overnight job flag.
OVERNIGHT_JOB=false
if [[ "$HOSTNAME" == *"smrc-chi22"* ]]; then
  OVERNIGHT_JOB=true
fi

# Working directory.
model_dir=$HOME/scripts/model
if [[ "$OVERNIGHT_JOB" == "true" ]]; then
  model_dir=$HOME/paramjobs/scripts/model
fi
cd $model_dir || {
  echo "Cannot change to $model_dir" >&2
  exit 1
}

# Output directory
if [[ ! -e hffit ]]; then
  if [[ "$OVERNIGHT_JOB" == "true" ]]; then
    ln -s $HOME/paramjobs/hffit hffit
  else
    ln -s $HOME/hffit2 hffit
  fi
else
  if [[ ! -d hffit ]]; then
    echo ERROR: hffit needs to be a directory.
    exit 1
  fi
fi

# Log directory.
yyyymmdd=`date +"%Y%m%d"`
yyyy=`date +"%Y"`
yyyymm=`date +"%Y%m"`
log_dir=$HOME/hffit2/log/model/$yyyy/$yyyymm
if [[ "$OVERNIGHT_JOB" == "true" ]]; then
  log_dir=$HOME/paramjobs/hffit/log/model/$yyyy/$yyyymm
fi
if [[ ! -e $log_dir ]]; then
	mkdir -p $log_dir || {
	echo "Cannot create log directory $log_dir" >&2
	exit 1
}
fi

# Parse args.
until (( $# < 1 )) || valid_market $1; do
	if [[ "$1" == "-p" ]]; then
		print=-p
	fi
	shift
done
# $1 = model (US, CA, etc.)
# $2 = index|sample|fit|ana
if [[ "$OVERNIGHT_JOB" == "true" ]]; then
  if (( $# == 0 )); then
    usage
    exit 1
  elif [[ "$2" != "index" ]]; then
    echo ERROR: [$2] not allowed on this machine $HOSTNAME
    exit 1
  fi
fi
if (( $# == 1 )); then
	usage
elif (( $# == 2 )) && valid_market $1 && valid_date $2; then
	((call_sample $1 tm $2 && call_fit $1 tm $2)&); call_index $1 $2 && call_sample $1 om $2 && (call_fit $1 om $2 &); (call_sample $1 ome $2 && call_fit $1 ome $2)& 
elif (( $# == 3 )) && valid_market $1 && valid_date $2 && [[ "$3" == "auto" ]]; then
	((call_sample $1 tm && call_fit $1 tm $2)&); call_index $1 && call_sample $1 om && (call_fit $1 om $2 &); (call_sample $1 ome && call_fit $1 ome $2)& 
elif valid_market $1 && valid_action $2; then
	case "$2" in
		index)  # index -------------------------------------------------------------
			if (( $# == 2 )); then
				call_index $1
			elif (( $# == 3 )); then
				call_index $1 $3
			elif (( $# == 4 )); then
				call_index $1 $3 $4
			else
				usage
			fi
			;;
		sample) # sample ------------------------------------------------------------
			if (( $# >= 3 )) && valid_type $3; then
				if (( $# == 3 )); then
					call_sample $1 $3
				elif (( $# == 4 )); then
					call_sample $1 $3 $4
				elif (( $# == 5 )); then
					call_sample $1 $3 $4 $5
				fi
			else
				if (( $# == 2 )); then
					call_sample_all $1
				elif (( $# == 3 )) && valid_date $3; then
					call_sample_all $1 $3
				elif (( $# == 4 )) && valid_range $3 $4; then
					call_sample_all $1 $3 $4
				else
					usage
				fi
			fi
			;;
		fit)    # fit ---------------------------------------------------------------
			if (( $# == 4 )) && valid_type $3 && valid_date $4; then
				call_fit $1 $3 $4
			elif (( $# == 3 )) && valid_date $3; then
				call_fit_all $1 $3
			else
				usage
			fi
			;;
		ana)    # ana ---------------------------------------------------------------
			if (( $# == 6 )) && valid_type $3; then
				call_ana $1 $3 $4 $5 $6
			elif (( $# == 5 )) && valid_type $3; then
				call_ana $1 $3 $4 $5
			elif (( $# == 5 )) && valid_date $3 && valid_range $4 $5; then
				call_ana_all $1 $3 $4 $5
			else
				usage
			fi
			;;
		write)  # write -------------------------------------------------------------
			if (( $# == 4 )) && valid_type $3 && valid_date $4; then
				call_write $1 $3 $4
			elif (( $# == 3 )) && valid_date $3; then
				call_write_all $1 $3
			fi
			;;
		*)
		usage
	esac
else
	usage
fi
exit 0

