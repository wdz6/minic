#!/bin/bash

APPFIX=""
WINOS=0

# OS类别
OSKind=`uname -s`
    
# 机器位数
OS3264=`uname -m`

OK_NUM=0
NG_NUM=0

# 单个测试用例测试
function dotestcase() 
{
    IRFILELIST=`ls $1*.c`

    # 要查找的C文件名
    IRFILE=""

    n=0
    for cfilename in $IRFILELIST
    do
        IRFILE=$cfilename
        n=`expr $n + 1`
    done

    if [ $n -ne 1 ]; then
        return
    fi

    # 去掉C文件后缀，保留文件名
    TESTNAME=${IRFILE%%.*}

    INFILE="${TESTNAME}.in"
    OUTFILE="${TESTNAME}.out"
    RESULTFILE="${TESTNAME}.result"

    LinuxDisID=$(lsb_release -i -s)
    LinuxRelease=$(lsb_release -r -s)

    CMDNAME="../IRCompiler/${OSKind}-${OS3264}/${LinuxDisID}-${LinuxRelease}/IRCompiler${APPFIX} -R ${IRFILE}"

    if [ -f ${INFILE} ]; then
        CMDNAME="${CMDNAME} < ${INFILE}"
    fi

    OUTSTR=`eval ${CMDNAME} 2>&1`
    RUNRESULT=$?

    if [ -n "${OUTSTR}" ]; then
        OUTSTR="${OUTSTR}\n"
    fi

    if [ ${WINOS} -eq 1 ]; then
        echo -e "${OUTSTR}${RUNRESULT}" > ${RESULTFILE}
    elif [[ $OSKind == "Darwin" ]]; then
        echo "${OUTSTR}${RUNRESULT}" > ${RESULTFILE}
    else
        echo -e "${OUTSTR}${RUNRESULT}" > ${RESULTFILE}
    fi

    diff -a --strip-trailing-cr "${RESULTFILE}" "${OUTFILE}" > /dev/null 2>&1

    if [ $? -ne 0 ]; then
        echo "${IRFILE} NG"
        NG_NUM=$(expr ${NG_NUM} + 1)
    else
        echo "${IRFILE} OK"
        OK_NUM=$(expr ${OK_NUM} + 1)
        rm -f ${RESULTFILE}
    fi
}

TestCaseNum_From=0
TestCaseNum_To=160

if [ $# -eq 1 ]; then
    TestCaseNum_From=$1
    TestCaseNum_To=$1
fi

if [ $# -ge 2 ]; then
    TestCaseNum_From=$1
    TestCaseNum_To=$2
fi

PlatformOS=`uname -a`

if [[ ${PlatformOS} =~ "MINGW" ]];then
    APPFIX=".exe"
    WINOS=1
    OSKind="MINGW"
fi

for ((i = $TestCaseNum_From; i <= $TestCaseNum_To; i ++))
do
    TestCaseNo=`printf '%03d' $i`
    dotestcase $TestCaseNo
done

echo "OK number=${OK_NUM}, NG number=${NG_NUM}"
