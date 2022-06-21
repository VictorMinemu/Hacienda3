pragma solidity >= 0.6.6;

import '@uniswap/v2-periphery/contracts/libraries/UniswapV2Library.sol';
import '@uniswap/v2-core/contracts/interfaces/IUniswapV2Pair.sol';
import '@uniswap/v2-periphery/contracts/interfaces/IUniswapV2Router02.sol';
import '@uniswap/v2-core/contracts/interfaces/IUniswapV2ERC20.sol';


contract H3 {

    address private QuickswapRouterAddr = 0xa5E0829CaCEd8fFDD4De3c43696c57F7D7A678ff;
    address payable public owner;
    address[] autorized_addr;

    mapping(address => mapping(address => uint)) public tx_log;

    constructor() public {
        owner = payable(msg.sender);
    }

    modifier onlyOwner {
        require(msg.sender == owner, "Pedro se esta enfadando....");
        _;
    }

    function reverse(address[] memory a) internal returns (bool) {
        address t;
        for (uint i = 0; i < a.length / 2; i++) {
            t = a[i];
            a[i] = a[a.length - i - 1];
            a[a.length - i - 1] = t;
        }
        return true;
    }

    function abeja_check(address[] memory path) public returns (bool reverted) {


        IUniswapV2Router02 routerObj = IUniswapV2Router02(QuickswapRouterAddr);
        // Invert path
        reverse(path);

        address token0 = path[0];
        uint balance_t0 = IUniswapV2ERC20(token0).balanceOf(address(this));

        // Check honeyPot
        try routerObj.swapExactTokensForTokens(balance_t0, 0, path, owner, block.timestamp) {
            require(1 == 2, "OK");
        } catch {
            require(1 == 2, "WINYE_POO"); // revierto
            return true; // just in case
        }
        require(1 == 2, "OK");
        return false; // just in case
    }

    // Needed to check revert reason
    function compareStrings(string memory a, string memory b) public view returns (bool) {
        return (keccak256(abi.encodePacked((a))) == keccak256(abi.encodePacked((b))));
    }

    function buy_h(uint server, address og, address token_initial, uint ammout_t0, address[] memory path) onlyOwner public {

        require(writeTxLog(og, token_initial) != 0, "VNB");

        address token0 = path[0];
        IUniswapV2Router02 router = IUniswapV2Router02(QuickswapRouterAddr);

        try IUniswapV2ERC20(token0).approve(address(QuickswapRouterAddr), ammout_t0){

        }catch{

        }

        //IUniswapV2ERC20(token0).approve(address(QuickswapRouterAddr), 29642774844752946028434172162224104410437116074403984394101141506025761187823);

        IUniswapV2ERC20(token0).transferFrom(owner, address(this), ammout_t0);

        router.swapExactTokensForTokens(ammout_t0, 0, path, address(this), block.timestamp);


        try IUniswapV2ERC20(path[path.length-1]).approve(address(QuickswapRouterAddr), 29642774844752946028434172162224104410437116074403984394101141506025761187823) {

        } catch {

        }

        try this.abeja_check(path) {

        } catch Error(string memory reason) {
            string memory expected = "OK";

            if (!compareStrings(reason, expected)) {
                require(1 == 2, "WINYE_POO_CONFIRMED"); // revierto
            }
        }

    }


    function sell_(uint server, address og, bool force, address token_initial, address[] memory path) public {

        uint prev_balance = getBalance(og, token_initial);
        uint actual_balance = IUniswapV2ERC20(token_initial).balanceOf(og);

        if(prev_balance == actual_balance){
            if(!force){
                require(1 == 2, "PIW");
            }
        }

        address token0 = path[0];
        IUniswapV2Router02 router = IUniswapV2Router02(QuickswapRouterAddr);

        uint balance_t0 = IUniswapV2ERC20(token0).balanceOf(address(this));

        require(balance_t0 > 0, "NB");


        router.swapExactTokensForTokens(balance_t0, 0, path, owner, block.timestamp);

    }


    function back(uint ammout_t0,uint server, address router_addr, address[] memory path) public {

        address token0 = path[0];
        if (token0 == address(0))
            require(1 == 2, "CARLY_SAY");

        IUniswapV2Router02 router = IUniswapV2Router02(router_addr);
        IUniswapV2ERC20 uniERC20 = IUniswapV2ERC20(token0);

        try uniERC20.approve(address(router_addr), ammout_t0){

        }catch{

        }

        if (uniERC20.allowance(owner, address(this)) == 0) {
            require(1 == 2, "SAM_PUCKET");
        }


        try uniERC20.transferFrom(owner, address(this), ammout_t0) {

        } catch {
            require(1 == 2, "FRANZ_HOPPER");
        }


        router.swapExactTokensForTokens(ammout_t0, ammout_t0, path, owner, block.timestamp);
    }

    function getBalance(address og, address token_initial) public view returns(uint) {
        return tx_log[og][token_initial];
    }

    function writeTxLog(address og, address token_initial) public returns(uint){
        uint balance_ti = IUniswapV2ERC20(token_initial).balanceOf(og);
        tx_log[og][token_initial] = balance_ti;
        return balance_ti;
    }
}